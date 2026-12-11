#include <filesystem>
#include <format>
#include <fstream>
#include <stdexcept>
#include <sstream>
#include <string>
#include <map>
#include <vector>
#include <nlohmann/json.hpp>
#include <asset.h>
#include <configuration.h>
#include <event.h>
#include <input.h>
#include <navigation.h>
#include <render.h>
#include <serialization.h>
#include <settings.h>
#include <sound.h>
#include <ui.h>

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(crt_filter_settings, enabled, spacing, color)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(graphics_settings, fullscreen, vsync, crt_filter)

namespace storage
{
    struct key_binding
    {
        std::string keyboard;
        std::string gamepad;
    };

    struct settings_state
    {
        graphics_settings graphics;
        bool muted;
        std::map<std::string, key_binding> controls;
    };

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(key_binding, keyboard, gamepad)
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(settings_state, graphics, muted, controls)
}

namespace
{
    enum class input_mode
    {
        navigation,
        input_recording,
    };

    struct input_state
    {
        input_mode mode;
        bool input_enabled;
        int selected;
    };

    input_state state;
    ui::settings_layout view;

    ui::setting_option create_checkbox_option(const std::string &name, bool *tracked)
    {
        ui::setting_option option
        {
            .name = view.label_template,
            .toggle = new ui::checkbox,
            .binding = nullptr,
        };

        option.name.text = name;
        *option.toggle = view.checkbox_template;
        option.toggle->color = option.name.color;
        option.toggle->checked = tracked;

        return option;
    }

    ui::setting_option create_binding_option(const std::string &action)
    {
        ui::setting_option option
        {
            .name = view.label_template,
            .toggle = nullptr,
            .binding = new ui::key_binding,
        };

        option.name.text = action;
        *option.binding = view.key_binding_template;
        option.binding->color = view.label_template.color;
        option.binding->label_template.color = view.label_template.color;
        const key_binding &binding = settings.controls[action];
        option.binding->keyboard = SDL_GetKeyName(binding.keyboard);
        option.binding->gamepad = SDL_GetGamepadStringForButton(binding.gamepad);

        return option;
    }

    void update_color(ui::setting_option &option, SDL_FColor color)
    {
        option.name.color = color;

        if (option.toggle)
        {
            option.toggle->color = color;
        }

        if (option.binding)
        {
            option.binding->color = color;
            option.binding->label_template.color = color;
        }
    }

    void handle_navigation_input()
    {
        if (input::active("cancel"))
        {
            save_settings();
            navigation::pop();
            sound::play(asset::global.cancel);

            return;
        }

        for (const auto &action : {"menu_down", "menu_up", "ok"})
        {
            if (input::finished(action))
            {
                state.input_enabled = true;
            }
        }

        if (!state.input_enabled)
        {
            return;
        }

        if (input::active("menu_down"))
        {
            state.input_enabled = false;
            update_color(view.options[state.selected], view.label_template.color);
            ++state.selected;
            state.selected %= view.options.size();
            update_color(view.options[state.selected], view.selected_color);
            sound::play(asset::global.menu_navigation);
        }

        if (input::active("menu_up"))
        {
            state.input_enabled = false;
            update_color(view.options[state.selected], view.label_template.color);
            --state.selected;

            if (state.selected < 0)
            {
                state.selected = view.options.size() + state.selected;
            }

            update_color(view.options[state.selected], view.selected_color);
            sound::play(asset::global.menu_navigation);
        }

        if (input::active("ok"))
        {
            state.input_enabled = false;

            if (view.options[state.selected].toggle)
            {
                *view.options[state.selected].toggle->checked = !*view.options[state.selected].toggle->checked;
                sound::play(asset::global.ok);
            }
            else if (view.options[state.selected].binding)
            {
                state.mode = input_mode::input_recording;
                input::finish_all_actions();
                input::skip_tracking();
                sound::play(asset::global.ok);

                return;
            }
        }
    }

    void handle_input_recording()
    {
        input::skip_tracking();
        SDL_Keycode key;
        SDL_GamepadButton button;
        const std::string &action = view.options[state.selected].name.text;

        if (event::read_first_key(key))
        {
            if (key != settings.controls["pause"].keyboard)
            {
                settings.controls[action].keyboard = key;
                view.options[state.selected].binding->keyboard = SDL_GetKeyName(key);
            }

            state.mode = input_mode::navigation;
        }
        else if (event::read_first_button(button))
        {
            if (button != settings.controls["pause"].gamepad)
            {
                settings.controls[action].gamepad = button;
                view.options[state.selected].binding->gamepad = SDL_GetGamepadStringForButton(button);
            }

            state.mode = input_mode::navigation;
        }
    }

    void handle_input()
    {
        switch (state.mode)
        {
            case input_mode::navigation:
                handle_navigation_input();
                break;
            case input_mode::input_recording:
                handle_input_recording();
                break;
            default:
                break;
        }
    }

    void render_view()
    {
        render::begin_frame();
        render::draw(view.title);
        render::draw(view.graphics);
        render::draw(view.sound);
        render::draw(view.controls);

        for (const auto &item : view.options)
        {
            render::draw(item.name);

            if (item.toggle)
            {
                render::draw(*item.toggle);
            }
            else if (item.binding)
            {
                render::draw(*item.binding);
            }
        }

        if (state.mode == input_mode::input_recording)
        {
            render::draw(view.input_recording_modal.background);
            render::draw(view.input_recording_modal.text);
        }
        
        render::end_frame();
    }
}

settings_state settings;

using json = nlohmann::ordered_json;

void load_settings(const std::string &path)
{
    if (!std::filesystem::exists(path))
    {
        throw std::runtime_error(std::format("Settings file not found: {}", path.c_str()));
    }

    std::ifstream input(path);
    json json_data = json::parse(input);
    storage::settings_state stored = json_data.get<storage::settings_state>();
    settings.graphics = stored.graphics;
    settings.muted = stored.muted;
    
    for (const auto &[action, binding] : stored.controls)
    {
        settings.controls[action] = key_binding
        {
            .keyboard = SDL_GetKeyFromName(binding.keyboard.c_str()),
            .gamepad = SDL_GetGamepadButtonFromString(binding.gamepad.c_str()),
        };
    }
}

void save_settings()
{
    render::apply_settings();
    sound::apply_settings();

    storage::settings_state stored
    {
        .graphics = settings.graphics,
        .muted = settings.muted,
    };

    for (const auto &[action, binding] : settings.controls)
    {
        stored.controls[action] =
        {
            .keyboard = SDL_GetKeyName(binding.keyboard),
            .gamepad = SDL_GetGamepadStringForButton(binding.gamepad),
        };
    }

    std::ofstream file(config.settings_path);
    file << json(stored).dump(4);
}

void init_settings()
{
    state =
    {
        .mode = input_mode::navigation,
        .input_enabled = true,
        .selected = 0,
    };

    view = ui::load_view<ui::settings_layout>("settings.json");

    view.options.push_back(create_checkbox_option("FULLSCREEN", &settings.graphics.fullscreen));
    view.options.push_back(create_checkbox_option("VSYNC", &settings.graphics.vsync));
    view.options.push_back(create_checkbox_option("CRT FILTER", &settings.graphics.crt_filter.enabled));
    size_t section_size = view.options.size();

    for (size_t i = 0; i < view.options.size(); ++i)
    {
        view.options[i].name.position.y = view.graphics.position.y + ((i + 1) * view.spacing);
        view.options[i].toggle->position.y = view.graphics.position.y + ((i + 1) * view.spacing);
    }

    view.options.push_back(create_checkbox_option("MUTE", &settings.muted));

    for (size_t i = 0; section_size + i < view.options.size(); ++i)
    {
        view.options[section_size + i].name.position.y = view.sound.position.y + ((i + 1) * view.spacing);
        view.options[section_size + i].toggle->position.y = view.sound.position.y + ((i + 1) * view.spacing);
    }

    section_size = view.options.size();
    view.options.push_back(create_binding_option("drop"));
    view.options.push_back(create_binding_option("strafe_left"));
    view.options.push_back(create_binding_option("strafe_right"));
    view.options.push_back(create_binding_option("rotate_left"));
    view.options.push_back(create_binding_option("rotate_right"));

    for (size_t i = 0; section_size + i < view.options.size(); ++i)
    {
        view.options[section_size + i].name.position.y = view.controls.position.y + ((i + 1) * view.spacing);
        view.options[section_size + i].binding->area.y = view.controls.position.y + ((i + 1) * view.spacing);
    }

    update_color(view.options[state.selected], view.selected_color);
}

void run_settings()
{
    handle_input();
    render_view();
}

void shutdown_settings()
{
    for (auto &item : view.options)
    {
        delete item.toggle;
        item.toggle = nullptr;

        delete item.binding;
        item.binding = nullptr;
    }
}

#include <format>
#include <fstream>
#include <stdexcept>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <nlohmann/json.hpp>
#include <configuration.h>
#include <input.h>
#include <navigation.h>
#include <serialization.h>
#include <settings.h>
#include <render.h>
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
        std::unordered_map<std::string, key_binding> controls;
    };

    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(key_binding, keyboard, gamepad)
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(settings_state, graphics, controls)
}

namespace
{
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
}

settings_state settings;

using json = nlohmann::ordered_json;

void load_settings(const std::filesystem::path &path)
{
    if (!std::filesystem::exists(path))
    {
        throw std::runtime_error(std::format("Settings file not found: {}", path.c_str()));
    }

    std::ifstream input(path);
    json json_data = json::parse(input);
    storage::settings_state stored = json_data.get<storage::settings_state>();
    settings.graphics = stored.graphics;
    
    for (const auto &[action, binding] : stored.controls)
    {
        settings.controls[action] = key_binding
        {
            .keyboard = SDL_GetKeyFromName(binding.keyboard.c_str()),
            .gamepad = SDL_GetGamepadButtonFromString(binding.gamepad.c_str()),
        };
    }

    settings.controls["menu_down"] = {.keyboard = SDLK_DOWN, .gamepad = SDL_GAMEPAD_BUTTON_DPAD_DOWN};
    settings.controls["menu_up"] = {.keyboard = SDLK_UP, .gamepad = SDL_GAMEPAD_BUTTON_DPAD_UP};
    settings.controls["ok"] = {.keyboard = SDLK_RETURN, .gamepad = SDL_GAMEPAD_BUTTON_SOUTH};
    settings.controls["cancel"] = {.keyboard = SDLK_ESCAPE, .gamepad = SDL_GAMEPAD_BUTTON_EAST};
    settings.controls["pause"] = {.keyboard = SDLK_ESCAPE, .gamepad = SDL_GAMEPAD_BUTTON_START};
}

void save_settings()
{
    render::apply_settings();
}

void init_settings()
{
    load_settings(config.settings_path);
    view = ui::load_view<ui::settings_layout>("settings.json");

    view.options.push_back(create_checkbox_option("FULLSCREEN", &settings.graphics.fullscreen));
    view.options.push_back(create_checkbox_option("VSYNC", &settings.graphics.vsync));
    view.options.push_back(create_checkbox_option("CRT FILTER", &settings.graphics.crt_filter.enabled));
    size_t section_count = view.options.size();

    for (size_t i = 0; i < view.options.size(); ++i)
    {
        view.options[i].name.position.y = view.graphics.position.y + (i + 1) * view.spacing;
        view.options[i].toggle->position.y = view.graphics.position.y + (i + 1) * view.spacing;
    }

    view.options.push_back(create_binding_option("drop"));
    view.options.push_back(create_binding_option("strafe_left"));
    view.options.push_back(create_binding_option("strafe_right"));
    view.options.push_back(create_binding_option("rotate_left"));
    view.options.push_back(create_binding_option("rotate_right"));

    for (size_t i = section_count; i < view.options.size(); ++i)
    {
        view.options[i].name.position.y = view.controls.position.y + (i - 2) * view.spacing;
        view.options[i].binding->area.y = view.controls.position.y + (i - 2) * view.spacing;
    }
}

void run_settings()
{
    if (input::active("cancel"))
    {
        navigation::pop();
    }

    render::begin_frame();
    render::draw(view.title);
    render::draw(view.graphics);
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

    render::end_frame();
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

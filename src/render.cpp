#include <algorithm>
#include <cmath>
#include <exception>
#include <format>
#include <SDL3/SDL.h>
#include <asset.h>
#include <configuration.h>
#include <render.h>
#include <settings.h>

namespace
{
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    float scalar = 1.0F;
    bool fullscreen = true;

    float scaled_font_height(float height)
    {
        return scalar * config.ui.font_height * height;
    }

    SDL_FColor draw_color()
    {
        SDL_FColor color;
        SDL_GetRenderDrawColorFloat(renderer, &color.r, &color.g, &color.b, &color.a);

        return color;
    }

    void draw_color(const SDL_FColor &color)
    {
        SDL_SetRenderDrawColorFloat(renderer, color.r, color.g, color.b, color.a);
    }
}

namespace render
{
    void init()
    {
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
        {
            throw std::runtime_error(std::format("Video Subsystem init failed: {}", SDL_GetError()));
        }

        SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;

        if (!SDL_CreateWindowAndRenderer(nullptr, 0, 0, flags, &window, &renderer))
        {
            throw std::runtime_error(std::format("Render init failed: {}", SDL_GetError()));
        }

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        apply_settings();
    }

    void shutdown()
    {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;

        SDL_DestroyWindow(window);
        window = nullptr;

        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }

    void adapt_to_window()
    {
        int window_width = 0;
        int window_height = 0;
        SDL_GetWindowSize(window, &window_width, &window_height);
        int unit = window_height / config.ui.aspect_ratio.height;

        if (unit * config.ui.aspect_ratio.width > window_width)
        {
            unit = window_width / config.ui.aspect_ratio.width;
        }

        SDL_Rect viewport
        {
            .w = unit * config.ui.aspect_ratio.width,
            .h = unit * config.ui.aspect_ratio.height,
        };

        viewport.x = (window_width - viewport.w) / 2;
        viewport.y = (window_height - viewport.h) / 2;
        SDL_SetRenderViewport(renderer, &viewport);
        scalar = (viewport.h * 1.0F) / config.ui.design_height;
    }

    void toggle_fullscreen()
    {
        SDL_SetWindowFullscreen(window, !fullscreen);
        fullscreen = !fullscreen;
    }

    void begin_frame()
    {
        SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0xFF);
        SDL_RenderClear(renderer);
    }

    void end_frame()
    {
        if (settings.graphics.crt_filter.enabled)
        {
            crt_filter_settings &settings = ::settings.graphics.crt_filter;

            SDL_FColor original_color;
            SDL_GetRenderDrawColorFloat(
                renderer,
                &original_color.r,
                &original_color.g,
                &original_color.b,
                &original_color.a);

            SDL_SetRenderDrawColorFloat(
                renderer, 
                settings.color.r,
                settings.color.g,
                settings.color.b,
                settings.color.a);

            SDL_Rect viewport;
            SDL_GetRenderViewport(renderer, &viewport);
            int density = static_cast<int>(std::round(scalar * settings.spacing));

            for (int i = 0; i <= viewport.w; i += density)
            {
                SDL_RenderLine(renderer, i, 0, i, viewport.h);
            }

            for (int i = 0; i <= viewport.h; i += density)
            {
                SDL_RenderLine(renderer, 0, i, viewport.w, i);
            }

            SDL_SetRenderDrawColorFloat(
                renderer,
                original_color.r,
                original_color.g,
                original_color.b,
                original_color.a);
        }

        SDL_RenderPresent(renderer);
    }

    void draw(const piece_grid &grid)
    {
        if (!grid.visible)
        {
            return;
        }

        SDL_Texture &texture = asset::texture(grid.piece.texture);
        SDL_SetTextureScaleMode(&texture, SDL_SCALEMODE_NEAREST);

        for (int row = 0; row < grid.height; ++row)
        {
            for (int column = 0; column < grid.width; ++column)
            {
                if (char piece_type = grid.parts[(row * grid.width) + column])
                {
                    SDL_FRect texture_area
                    {
                        .x = static_cast<float>(texture.h) * (piece_type - 1),
                        .y = 0,
                        .w = static_cast<float>(texture.h),
                        .h = static_cast<float>(texture.h),
                    };

                    SDL_FRect part_area
                    {
                        .x = scalar * (grid.position.x + (column * grid.piece.width)),
                        .y = scalar * (grid.position.y - (row * grid.piece.width)),
                        .w = scalar * grid.piece.width,
                        .h = scalar * -grid.piece.width,
                    };

                    SDL_RenderTexture(renderer, &texture, &texture_area, &part_area);
                }
            }
        }
    }

    void draw(const ui::label &label)
    {
        if (!label.visible)
        {
            return;
        }

        ui::font &font = asset::font(label.font);
        const float symbol_height = scaled_font_height(label.font_size);
        const float symbol_width = symbol_height * font.width;

        SDL_Texture *texture = SDL_CreateTexture(
            renderer,
            SDL_PIXELFORMAT_RGBA8888,
            SDL_TextureAccess::SDL_TEXTUREACCESS_TARGET,
            symbol_height,
            symbol_height);

        SDL_FRect render_area
        {
            .x = scalar * label.position.x,
            .y = scalar * label.position.y,
            .w = symbol_width,
            .h = symbol_height
        };

        SDL_FColor color;
        SDL_GetRenderDrawColorFloat(renderer, &color.r, &color.g, &color.b, &color.a);
        SDL_SetRenderDrawColorFloat(renderer, 0, 0, 0, 0);

        for (auto symbol : label.text)
        {
            auto &vertices = font.symbols[symbol];

            for (auto &v : vertices)
            {
                v.color = label.color;
            }

            SDL_SetRenderTarget(renderer, texture);
            SDL_RenderClear(renderer);
            SDL_SetRenderScale(renderer, symbol_height, symbol_height);
            SDL_RenderGeometry(renderer, nullptr, vertices.data(), vertices.size(), nullptr, 0);
            SDL_SetRenderTarget(renderer, nullptr);

            float empty_offset = 0.5 * (symbol_height - symbol_width);
            SDL_FRect texture_area{.x = empty_offset, .y = 0, .w = symbol_width, .h = symbol_height};
            SDL_RenderTexture(renderer, texture, &texture_area, &render_area);
            render_area.x += symbol_width;
        }

        SDL_SetRenderDrawColorFloat(renderer, color.r, color.g, color.b, color.a);
        SDL_DestroyTexture(texture);
    }

    void draw(const ui::colored_area &quad)
    {
        SDL_FColor original_color = draw_color();
        draw_color(quad.color);
        
        SDL_FRect scaled_area
        {
            .x = scalar * quad.area.x,
            .y = scalar * quad.area.y,
            .w = scalar * quad.area.w,
            .h = scalar * quad.area.h,
        };

        SDL_RenderFillRect(renderer, &scaled_area);
        draw_color(original_color);
    }

    void draw(const ui::checkbox checkbox)
    {
        SDL_FColor original = draw_color();
        draw_color(checkbox.color);

        SDL_FRect area
        {
            .x = scalar * checkbox.position.x,
            .y = scalar * checkbox.position.y,
            .w = scalar * checkbox.width,
            .h = scalar * checkbox.width,
        };

        SDL_RenderFillRect(renderer, &area);

        draw_color(original);
        float border = scalar * checkbox.width * 0.125F;
        area.x += border;
        area.y += border;
        area.w -= 2 * border;
        area.h -= 2 * border;
        SDL_RenderFillRect(renderer, &area);

        if (*checkbox.checked)
        {
            draw_color(checkbox.color);
            area.x += border;
            area.y += border;
            area.w -= 2 * border;
            area.h -= 2 * border;
            SDL_RenderFillRect(renderer, &area);
        }

        draw_color(original);
    }

    void draw(const ui::key_binding binding)
    {
        SDL_FColor original = draw_color();
        draw_color(binding.color);

        SDL_FRect area
        {
            .x = binding.area.x,
            .y = binding.area.y,
            .w = binding.area.w,
            .h = binding.area.h,
        };

        SDL_FRect scaled_area =
        {
            .x = scalar * area.x,
            .y = scalar * area.y,
            .w = scalar * area.w,
            .h = scalar * area.h,
        };

        SDL_RenderFillRect(renderer, &scaled_area);

        draw_color(original);
        float border = binding.area.h * 0.125F;
        area.x += border;
        area.y += border;
        area.w = (0.5F * binding.area.w) - (1.5F * border);
        area.h -= 2.0F * border;

        scaled_area =
        {
            .x = scalar * area.x,
            .y = scalar * area.y,
            .w = scalar * area.w,
            .h = scalar * area.h,
        };

        SDL_RenderFillRect(renderer, &scaled_area);
        ui::label label = binding.label_template;
        label.position = {.x = area.x + border, .y = area.y};
        label.text = binding.keyboard;
        draw(label);

        area.x += area.w + border;
        scaled_area =
        {
            .x = scalar * area.x,
            .y = scalar * area.y,
            .w = scalar * area.w,
            .h = scalar * area.h,
        };

        SDL_RenderFillRect(renderer, &scaled_area);
        label.position = {.x = area.x + border, .y = area.y};
        label.text = binding.gamepad;
        draw(label);

        draw_color(original);
    }

    SDL_Texture *load_texture(SDL_Surface *surface)
    {
        return SDL_CreateTextureFromSurface(renderer, surface);
    }

    void unload_texture(SDL_Texture *texture)
    {
        if (!texture)
        {
            return;
        }

        SDL_DestroyTexture(texture);
    }

    void apply_settings()
    {
        SDL_SetWindowFullscreen(window, settings.graphics.fullscreen);
        SDL_SetRenderVSync(renderer, settings.graphics.vsync);
    }
}


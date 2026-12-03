#ifndef TETRIS_ASSET_H
#define TETRIS_ASSET_H

#include <filesystem>
#include <SDL3/SDL.h>
#include <font.h>

namespace asset
{
    using id_type = unsigned int;

    struct audio_buffer
    {
        Uint8 *bytes;
        Uint32 length;
    };

    void init();
    id_type load_font(const std::filesystem::path &path);
    id_type load_texture(const std::filesystem::path &path);
    id_type load_audio(const std::filesystem::path &path);
    void unload_all();
    void unload_texture(id_type id);
    void unload_audio(id_type id);
    ui::font &font(id_type id);
    SDL_Texture &texture(id_type id);
    audio_buffer &audio(id_type id);
}

#endif

#include <cstdint>
#include <exception>
#include <format>
#include <fstream>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include <SDL3/SDL.h>
#include <asset.h>
#include <configuration.h>
#include <font.h>
#include <render.h>

namespace
{
    using namespace asset;
    const id_type initial_id_value = 0;

    id_type last_id;
    std::unordered_map<id_type, ui::font> fonts;
    std::unordered_map<id_type, SDL_Texture *> textures;
    std::unordered_map<id_type, audio_buffer> audio_buffers;

    audio_buffer load_wav(std::ifstream &input)
    {
        struct wav_header
        {
            std::uint32_t file_type_block_id;
            std::uint32_t file_size;
            std::uint32_t file_format_id;
            std::uint32_t format_block_id;
            std::uint32_t block_size;
            std::uint16_t audio_format;
            std::uint16_t channels;
            std::uint32_t frequency;
            std::uint32_t bytes_per_second;
            std::uint16_t bytes_per_block;
            std::uint16_t bits_per_sample;
            std::uint32_t data_block_id;
            std::uint32_t sample_data_size;
        } header;

        input.read(reinterpret_cast<char *>(&header), sizeof(header));

        audio_buffer buffer
        {
            .bytes = new Uint8[header.sample_data_size],
            .length = header.sample_data_size,
        };

        input.read(reinterpret_cast<char *>(buffer.bytes), buffer.length);

        return buffer;
    }
}

namespace asset
{
    sound_collection global;

    void init()
    {
        last_id = initial_id_value;
        load_font(config.font_path);

        global.menu_navigation = load_audio("asset/sounds/menu_navigation.wav");
        global.ok = load_audio("asset/sounds/ok.wav");
        global.cancel = load_audio("asset/sounds/cancel.wav");
    }

    id_type load_font(const std::filesystem::path &path)
    {
        using json = nlohmann::ordered_json;

        if (!std::filesystem::exists(path))
        {
            throw std::runtime_error(std::format("Font asset not existing: {}", path.c_str()));
        }

        std::ifstream input(path);
        json json_data = json::parse(input);
        ui::storage::font stored = json_data.get<ui::storage::font>();
        ui::font loaded{.width = stored.width};
        loaded.symbols.reserve(stored.symbols.size());

        for (const auto &symbol : stored.symbols)
        {
            loaded.symbols[symbol.code].reserve(stored.symbols.size());

            for (const auto &v : symbol.vertices)
            {
                loaded.symbols[symbol.code].push_back(
                    SDL_Vertex
                    {
                        .position{.x = v.x, .y = v.y},
                    });
            }
        }

        ++last_id;
        fonts[last_id] = std::move(loaded);

        return last_id;
    }

    id_type load_texture(const std::filesystem::path &path)
    {
        if (!std::filesystem::exists(path))
        {
            throw std::runtime_error(std::format("Texture asset not existing: {}", path.c_str()));
        }

        SDL_Surface *surface = SDL_LoadBMP(path.c_str());

        if (!surface)
        {
            throw std::runtime_error(std::format("Texture asset loading failed. Error: {}, path: {}", SDL_GetError(), path.c_str()));
        }

        SDL_Texture *texture = render::load_texture(surface);

        if (!texture)
        {
            throw std::runtime_error(std::format("Texture asset loading failed. Error: {}, path: {}", SDL_GetError(), path.c_str()));
        }

        SDL_DestroySurface(surface);
        ++last_id;
        textures[last_id] = texture;

        return last_id;
    }

    id_type load_audio(const std::filesystem::path &path)
    {
        if (!std::filesystem::exists(path))
        {
            throw std::runtime_error(std::format("Sound asset not existing: {}", path.c_str()));
        }

        std::ifstream input(path);
        audio_buffer buffer = load_wav(input);
        ++last_id;
        audio_buffers[last_id] = buffer;

        return last_id;
    }

    void unload_texture(id_type id)
    {
        if (textures.contains(id))
        {
            render::unload_texture(textures[id]);
            textures.erase(id);
        }
    }

    void unload_audio(id_type id)
    {
        if (audio_buffers.contains(id))
        {
            delete[] audio_buffers[id].bytes;
            audio_buffers.erase(id);
        }
    }

    void unload_all()
    {
        fonts.clear();

        while (!textures.empty())
        {
            auto it = textures.begin();
            unload_texture(it->first);
        }

        while (!audio_buffers.empty())
        {
            auto it = audio_buffers.begin();
            unload_audio(it->first);
        }
    }

    ui::font &font(id_type id)
    {
        return fonts.at(id);
    }

    SDL_Texture &texture(id_type id)
    {
        return *textures.at(id);
    }

    audio_buffer &audio(id_type id)
    {
        return audio_buffers.at(id);
    }
}

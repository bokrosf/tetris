#include <SDL3/SDL.h>
#include <asset.h>
#include <settings.h>
#include <sound.h>

namespace
{
    SDL_AudioDeviceID device;
    const size_t channel_count = 2;
    const size_t default_channel_id = 0;
    SDL_AudioStream *channels[channel_count];

    const SDL_AudioSpec audio_format =
    {
        .format = SDL_AUDIO_S16LE,
        .channels = 2,
        .freq = 41000,
    };
}

namespace sound
{
    void init()
    {
        device = 0;

        for (size_t i = 0; i < channel_count; ++i)
        {
            channels[i] = nullptr;
        }

        if (!SDL_Init(SDL_INIT_AUDIO))
        {
            return;
        }

        device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio_format);

        if (!device)
        {
            return;
        }

        for (size_t i = 0; i < channel_count; ++i)
        {
            channels[i] = SDL_CreateAudioStream(nullptr, &audio_format);

            if (!channels[i])
            {
                for (size_t j = 0; j < i; ++j)
                {
                    SDL_DestroyAudioStream(channels[j]);
                }

                SDL_CloseAudioDevice(device);
                device = 0;
                SDL_QuitSubSystem(SDL_INIT_AUDIO);

                return;
            }
        }

        SDL_BindAudioStreams(device, channels, channel_count);
        SDL_ResumeAudioDevice(device);
        apply_settings();
    }

    void shutdown()
    {
        SDL_UnbindAudioStreams(channels, channel_count);

        for (size_t i = 0; i < channel_count; ++i)
        {
            SDL_DestroyAudioStream(channels[i]);
        }

        SDL_CloseAudioDevice(device);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }

    void play(asset::id_type id)
    {
        play(id, default_channel_id);
    }

    void play(asset::id_type id, unsigned int channel)
    {
        if (channel >= channel_count)
        {
            return;
        }

        SDL_ClearAudioStream(channels[channel]);
        asset::audio_buffer buffer = asset::audio(id);
        SDL_PutAudioStreamData(channels[channel], buffer.bytes, buffer.length);
    }

    void apply_settings()
    {
        SDL_SetAudioDeviceGain(device, !settings.muted);
    }
}

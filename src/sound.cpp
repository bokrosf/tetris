#include <SDL3/SDL.h>
#include <asset.h>
#include <sound.h>

namespace
{
    SDL_AudioDeviceID device;
    SDL_AudioStream *stream;
}

namespace sound
{
    void init()
    {
        device = 0;
        stream = nullptr;

        if (!SDL_Init(SDL_INIT_AUDIO))
        {
            return;
        }

        device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);

        if (!device)
        {
            return;
        }

        stream = SDL_CreateAudioStream(nullptr, nullptr);

        if (!stream)
        {
            SDL_CloseAudioDevice(device);
            device = 0;
            SDL_QuitSubSystem(SDL_INIT_AUDIO);

            return;
        }

        SDL_BindAudioStream(device, stream);
        SDL_ResumeAudioDevice(device);
    }

    void shutdown()
    {
        if (!stream)
        {
            return;
        }

        SDL_UnbindAudioStream(stream);
        SDL_DestroyAudioStream(stream);
        SDL_CloseAudioDevice(device);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }

    void play(asset::id_type id)
    {
        if (!stream)
        {
            return;
        }

        SDL_ClearAudioStream(stream);
        asset::audio_buffer buffer = asset::audio(id);
        SDL_PutAudioStreamData(stream, buffer.bytes, buffer.length);
    }
}

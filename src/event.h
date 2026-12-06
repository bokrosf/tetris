#ifndef TETRIS_EVENT_H
#define TETRIS_EVENT_H

#include <vector>
#include <SDL3/SDL.h>

namespace event
{
    void init();
    void shutdown();
    void read_all();
    bool occured(SDL_EventType type);
    const std::vector<SDL_Event> &queue();
    bool read_first_key(SDL_Keycode &keyboard);
    bool read_first_button(SDL_GamepadButton &button);
}

#endif

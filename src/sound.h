#ifndef TETRIS_SOUND_H
#define TETRIS_SOUND_H

#include <asset.h>

namespace sound
{
    void init();
    void shutdown();
    void play(asset::id_type id);
    void play(asset::id_type id, unsigned int channel);
    void apply_settings();
}

#endif

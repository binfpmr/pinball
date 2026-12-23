#pragma once
#include "game.hpp"
#include "raylib.h"

// All sound effects are synthesised at start-up; there are no audio files.
class Sounds {
public:
    Sounds();
    ~Sounds();
    void play(const Event& e);

private:
    Sound sounds[(int)Sfx::Count];
    bool ready;
};

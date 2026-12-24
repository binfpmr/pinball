#pragma once
#include "game.hpp"

// What the player asks for, from the keyboard or any connected gamepad.
struct Controls {
    Input game;
    bool newGame = false;
    bool fullscreen = false;
    bool wholeTable = false;
};
// The action button (Space, or A on the gamepad) pulls the spring when the ball
// is in the launch lane, and moves all flippers otherwise.
Controls readControls(bool ballInLane);
bool gamepadConnected();

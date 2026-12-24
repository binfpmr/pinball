#include "controls.hpp"
#include "raylib.h"
#include <initializer_list>

namespace {
constexpr int PADS = 4;

bool keyDown(std::initializer_list<int> keys) {
    for (int k : keys)
        if (IsKeyDown(k)) return true;
    return false;
}

bool padDown(std::initializer_list<int> buttons) {
    for (int pad = 0; pad < PADS; pad++)
        for (int b : buttons)
            if (IsGamepadAvailable(pad) && IsGamepadButtonDown(pad, b)) return true;
    return false;
}

bool padPressed(int button) {
    for (int pad = 0; pad < PADS; pad++)
        if (IsGamepadAvailable(pad) && IsGamepadButtonPressed(pad, button)) return true;
    return false;
}
}

bool gamepadConnected() {
    for (int pad = 0; pad < PADS; pad++)
        if (IsGamepadAvailable(pad)) return true;
    return false;
}

Controls readControls(bool ballInLane) {
    // raylib names buttons by position; the Xbox names are on the right.
    bool action = keyDown({KEY_SPACE}) || padDown({GAMEPAD_BUTTON_RIGHT_FACE_DOWN});       // A
    Controls c;
    c.game.left = keyDown({KEY_LEFT, KEY_A}) || (action && !ballInLane) ||
                  padDown({GAMEPAD_BUTTON_LEFT_TRIGGER_1, GAMEPAD_BUTTON_LEFT_TRIGGER_2,   // LB, LT
                           GAMEPAD_BUTTON_LEFT_FACE_LEFT});                                // D-pad
    c.game.right = keyDown({KEY_RIGHT, KEY_D}) || (action && !ballInLane) ||
                   padDown({GAMEPAD_BUTTON_RIGHT_TRIGGER_1, GAMEPAD_BUTTON_RIGHT_TRIGGER_2,  // RB, RT
                            GAMEPAD_BUTTON_LEFT_FACE_RIGHT, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT});  // D-pad, B
    c.game.plunger = (action && ballInLane) || keyDown({KEY_DOWN}) ||
                     padDown({GAMEPAD_BUTTON_LEFT_FACE_DOWN});                             // D-pad
    c.newGame = IsKeyPressed(KEY_R) || padPressed(GAMEPAD_BUTTON_MIDDLE_RIGHT);            // Menu
    c.fullscreen = IsKeyPressed(KEY_F) || IsKeyPressed(KEY_F11) ||
                   padPressed(GAMEPAD_BUTTON_MIDDLE_LEFT);                                 // View
    c.wholeTable = keyDown({KEY_TAB}) || padDown({GAMEPAD_BUTTON_RIGHT_FACE_UP});          // Y
    return c;
}

#pragma once

// Full screen on and off. raylib's own ToggleBorderlessWindowed() cannot leave
// full screen on GNOME: the window stays big and loses the keyboard focus. So
// this asks GLFW, which is inside raylib, for a real full-screen window.
class Fullscreen {
public:
    void toggle();
    void update();  // call once per frame

private:
    bool on = false;
    int x = 0, y = 0, w = 0, h = 0;  // the window before full screen
    int restoreIn = 0;               // frames until its size is set again
};

#include "fullscreen.hpp"
#include "raylib.h"

extern "C" {  // from GLFW, which raylib does not expose in its headers
struct GLFWwindow;
struct GLFWmonitor;
GLFWwindow* glfwGetCurrentContext(void);
GLFWmonitor** glfwGetMonitors(int* count);
void glfwSetWindowMonitor(GLFWwindow*, GLFWmonitor*, int x, int y, int w, int h, int refreshRate);
}

void Fullscreen::toggle() {
    constexpr int ANY_RATE = -1;
    GLFWwindow* window = glfwGetCurrentContext();
    if (!on) {
        int count = 0, m = GetCurrentMonitor();
        GLFWmonitor** monitors = glfwGetMonitors(&count);
        if (m < 0 || m >= count) return;
        if (restoreIn == 0) {  // otherwise the saved values are still the right ones
            Vector2 p = GetWindowPosition();
            x = (int)p.x, y = (int)p.y, w = GetScreenWidth(), h = GetScreenHeight();
        }
        restoreIn = 0;
        glfwSetWindowMonitor(window, monitors[m], 0, 0, GetMonitorWidth(m), GetMonitorHeight(m), ANY_RATE);
        HideCursor();
    } else {
        glfwSetWindowMonitor(window, nullptr, x, y, w, h, ANY_RATE);
        ShowCursor();
        restoreIn = 15;
    }
    on = !on;
}

// The desktop puts the title bar back a little after leaving full screen, which
// shifts and shrinks the window; set it right once that is done.
void Fullscreen::update() {
    if (restoreIn == 0 || --restoreIn > 0) return;
    SetWindowSize(w, h);
    SetWindowPosition(x, y);
}

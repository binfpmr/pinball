#pragma once
#include "raylib.h"

// Table art. The picture is about 300 x 300 units times scale, centred on the
// given point. It faces right, or left when flipped. Colours are blended with
// the background so that the ball stands out.
struct UnicornStyle {
    Color body;
    bool flip = false;
    bool ballOnHorn = false;
};
void drawUnicorn(Vector2 center, float scale, const UnicornStyle& style, Color background);

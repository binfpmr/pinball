#pragma once
#include "raylib.h"

// Table art. Each picture is about 300 x 300 units times scale, centred on the
// given point. Colours are blended with
// the background so that the ball stands out.
struct UnicornStyle {
    Color body;
    bool flip = false;  // face left instead of right
    bool ballOnHorn = false;
};
void drawUnicorn(Vector2 center, float scale, const UnicornStyle& style, Color background);

struct OwlStyle {
    Color body, belly, eyes;
    bool wink = false;
};
void drawOwl(Vector2 center, float scale, const OwlStyle& style, Color background);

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

enum class FrogMood { Awake, Open, Full, Asleep };
struct FrogStyle {
    Color body, belly;
    bool warts = false;  // a toad
};
// Centred on the mouth. Not blended with the background: it is part of the game.
void drawFrog(Vector2 mouth, float scale, const FrogStyle& style, FrogMood mood);
// Zs floating up from a sleeping frog; time is in seconds.
void drawSnore(Vector2 mouth, float time);

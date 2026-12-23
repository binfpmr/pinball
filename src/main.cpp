#include "game.hpp"
#include "raylib.h"
#include "sounds.hpp"
#include <algorithm>
#include <cstring>

static Vector2 v2(Vec v) { return {v.x, v.y}; }

static void centered(const char* text, float cx, float y, int size, Color c) {
    DrawText(text, (int)(cx - MeasureText(text, size) / 2.0f), (int)y, size, c);
}

static void draw(const Game& g) {
    for (const auto& s : g.segments) {
        Color c = LIGHTGRAY;
        float w = 2 * WALL_R;
        switch (s.kind) {
            case Kind::Wall: break;
            case Kind::Gate: c = DARKGRAY; w = 2; break;
            case Kind::Sling: c = s.flash > 0 ? WHITE : ORANGE; w = 6; break;
            case Kind::Target:
                c = s.flash > 0 ? WHITE : s.lit ? GREEN : Color{0, 90, 40, 255};
                w = 8;
                break;
        }
        DrawLineEx(v2(s.a), v2(s.b), w, c);
        if (s.kind == Kind::Wall) {  // round the joints
            DrawCircleV(v2(s.a), WALL_R, c);
            DrawCircleV(v2(s.b), WALL_R, c);
        }
    }

    for (const auto& b : g.bumpers) {
        bool hit = b.flash > 0;
        DrawCircleV(v2(b.pos), b.r, hit ? WHITE : MAGENTA);
        DrawCircleV(v2(b.pos), b.r - 5, hit ? PINK : BLACK);
        DrawCircleV(v2(b.pos), 10, hit ? WHITE : MAGENTA);
    }

    for (const auto& f : g.flippers) {
        constexpr int N = 24;  // a tapered bar drawn as overlapping circles
        for (int i = 0; i <= N; i++) {
            float t = (float)i / N;
            DrawCircleV(v2(f.pivot + (f.tip() - f.pivot) * t), Flipper::radius(t), SKYBLUE);
        }
        DrawCircleV(v2(f.pivot), 4, BLACK);
    }

    // Plunger head and its spring.
    float head = PLUNGER_Y + g.pull, cx = (LANE_X + 570) / 2;
    DrawRectangleRec({cx - 18, head, 36, 6}, RED);
    constexpr int COILS = 8;
    float top = head + 6, dy = (870 - top) / COILS;
    for (int i = 0; i < COILS; i++) {
        float side = i % 2 ? 12.0f : -12.0f;
        DrawLineEx({cx + side, top + i * dy}, {cx - side, top + (i + 1) * dy}, 2, GRAY);
    }

    if (!g.over) DrawCircleV(v2(g.ball), BALL_R, WHITE);

    DrawText(TextFormat("%06d", g.score), 12, 10, 30, WHITE);
    const char* high = TextFormat("HI %06d", g.highScore);
    DrawText(high, 588 - MeasureText(high, 20), 10, 20, GRAY);
    for (int i = 0; i < g.ballsLeft; i++) DrawCircle(20 + i * 20, 54, 6, WHITE);

    if (g.over) {
        centered("GAME OVER", 275, 480, 44, RED);
        centered("press SPACE", 275, 535, 22, WHITE);
    } else if (g.ballInLane() && length(g.vel) < 100) {
        centered("hold SPACE, then release", 275, 510, 20, GRAY);
        centered("LEFT / RIGHT: flippers", 275, 536, 20, GRAY);
    }
}

// Options:  --demo               the computer plays
//           --screenshot N       demo for N seconds, save screenshot.png, quit
int main(int argc, char** argv) {
    bool demo = argc > 1 && !std::strcmp(argv[1], "--demo");
    double shotAt = 0;
    if (argc > 2 && !std::strcmp(argv[1], "--screenshot")) demo = true, shotAt = TextToFloat(argv[2]);

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow((int)TABLE_W, (int)TABLE_H, "Pinball");
    // Shrink the window if the table is too tall for this screen.
    if (int h = GetMonitorHeight(GetCurrentMonitor()) - 100; h > 300 && h < TABLE_H)
        SetWindowSize((int)(h * TABLE_W / TABLE_H), h);
    SetTargetFPS(120);

    {
        Sounds sounds;
        Game game;
        Bot bot;
        float pending = 0;
        while (!WindowShouldClose()) {
            Input in{IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A),
                     IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D),
                     IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_DOWN)};
            // Fixed physics steps, whatever the frame rate.
            for (pending += std::min(GetFrameTime(), 0.05f); pending >= STEP; pending -= STEP)
                game.step(demo ? bot.think(game) : in);
            for (const auto& e : game.events) sounds.play(e);
            game.events.clear();

            float w = (float)GetScreenWidth(), h = (float)GetScreenHeight();
            float zoom = std::min(w / TABLE_W, h / TABLE_H);
            Camera2D cam{{(w - TABLE_W * zoom) / 2, (h - TABLE_H * zoom) / 2}, {0, 0}, 0, zoom};
            BeginDrawing();
            ClearBackground(BLACK);
            BeginMode2D(cam);
            draw(game);
            EndMode2D();
            EndDrawing();

            if (shotAt > 0 && GetTime() > shotAt) {
                TakeScreenshot("screenshot.png");
                break;
            }
        }
    }
    CloseWindow();
}

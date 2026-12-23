#include "art.hpp"
#include "fullscreen.hpp"
#include "game.hpp"
#include "raylib.h"
#include "sounds.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>

constexpr float VIEW_H = 900;            // part of the table seen at once
constexpr float SCROLL_GAIN = 4;         // higher: the view follows more tightly
constexpr float SCROLL_MAX = 1500;       // px/s
constexpr float SCROLL_MARGIN = 60;      // keep the ball this far inside the view

constexpr Color CLOTH{14, 26, 64, 255};        // table surface
constexpr Color CLOTH_FLASH{36, 66, 150, 255};  // at the peak of a flash

static Vector2 v2(Vec v) { return {v.x, v.y}; }

static void centered(const char* text, float cx, float y, int size, Color c) {
    DrawText(text, (int)(cx - MeasureText(text, size) / 2.0f), (int)y, size, c);
}

static void drawRail(const Rail& r) {
    Color c = r.flash > 0 ? WHITE : Color{90, 150, 255, 255};
    Vec prevSide;
    float nextTie = 0;
    for (size_t i = 0; i < r.pts.size(); i++) {
        Vec d = r.pts[std::min(i + 1, r.pts.size() - 1)] - r.pts[i ? i - 1 : 0];
        Vec side = Vec{-d.y, d.x} * (11 / length(d));
        if (r.dist[i] >= nextTie) {
            DrawLineEx(v2(r.pts[i] - side), v2(r.pts[i] + side), 1.5f, Color{50, 80, 140, 255});
            nextTie += 28;
        }
        if (i > 0) {
            DrawLineEx(v2(r.pts[i - 1] - prevSide), v2(r.pts[i] - side), 3, c);
            DrawLineEx(v2(r.pts[i - 1] + prevSide), v2(r.pts[i] + side), 3, c);
        }
        prevSide = side;
    }
    // Arrow at the entrance.
    Vec d = (r.pts[1] - r.pts[0]) * (1 / r.dist[1]), n{-d.y, d.x}, p = r.pts[0];
    DrawLineEx(v2(p - d * 14 + n * 12), v2(p), 4, YELLOW);
    DrawLineEx(v2(p - d * 14 - n * 12), v2(p), 4, YELLOW);
}

static void drawFrogs(const Game& g) {
    static const FrogStyle styles[] = {
        {{90, 200, 80, 255}, {225, 245, 170, 255}},
        {{165, 125, 75, 255}, {230, 210, 165, 255}, true},
        {{50, 190, 160, 255}, {205, 250, 225, 255}},
        {{240, 120, 60, 255}, {255, 225, 170, 255}},
        {{135, 145, 70, 255}, {225, 225, 165, 255}, true},
        {{150, 215, 60, 255}, {245, 250, 190, 255}},
    };
    for (int i = 0; i < (int)g.frogs.size(); i++) {
        FrogMood mood = g.frogs[i].awake > 0 ? FrogMood::Awake : FrogMood::Asleep;
        if (g.inFrog == i) mood = g.swallowed() ? FrogMood::Full : FrogMood::Open;
        Vector2 mouth = v2(g.frogs[i].mouth);
        drawFrog(mouth, 0.26f, styles[i % std::size(styles)], mood);
        if (mood == FrogMood::Asleep) drawSnore(mouth, (float)GetTime() + i * 1.7f);
    }
}

static void drawTongue(const Game& g) {
    if (g.inFrog < 0 || g.swallowed()) return;
    const Color pink{255, 105, 140, 255};
    Vec from = g.frogs[g.inFrog].mouth + Vec{0, 4}, tip = g.tongueTip();
    DrawLineEx(v2(from), v2(tip), 7, pink);
    DrawCircleV(v2(tip), 9, pink);
}

static void drawBall(const Game& g) {
    if (g.swallowed()) return;
    float r = BALL_R;
    if (g.inHole >= 0) r *= std::max(0.0f, 1 - g.holeTime / 0.3f);  // sinks in
    if (g.onRail >= 0) r *= 1.15f;                                  // closer to the eye
    if (g.inHole < 0) DrawCircleV(v2(g.ball), r + 2, BLACK);        // stands out from the art
    DrawCircleV(v2(g.ball), r, WHITE);
}

// Three soft pulses, each weaker than the last, when the frogs wake up.
static Color clothColor(const Game& g) {
    float left = g.wakeFlash / WAKE_FLASH;  // 1 at the start, 0 when over
    float k = left * (0.5f - 0.5f * std::cos(2 * PI * 3 * left));
    auto mix = [k](int a, int b) { return (unsigned char)(a + (b - a) * k); };
    return {mix(CLOTH.r, CLOTH_FLASH.r), mix(CLOTH.g, CLOTH_FLASH.g), mix(CLOTH.b, CLOTH_FLASH.b), 255};
}

static void drawTable(const Game& g) {
    const Color cloth = clothColor(g);
    // The surface: arch, playfield, launch lane, and the funnel to the flippers.
    DrawCircleSector({300, 300}, 270, 180, 360, 96, cloth);
    DrawRectangleRec({30, 300, LANE_X - 30, 2180}, cloth);
    DrawRectangleRec({LANE_X, 300, 570 - LANE_X, 2370}, cloth);
    DrawTriangle({30, 2480}, {165, 2582}, {385, 2582}, cloth);
    DrawTriangle({30, 2480}, {385, 2582}, {LANE_X, 2480}, cloth);
    DrawTriangle({165, 2582}, {275, 2642}, {385, 2582}, cloth);

    drawUnicorn({275, 1450}, 0.8f, {.body = {205, 185, 240, 255}, .ballOnHorn = true}, cloth);
    drawUnicorn({165, 760}, 0.5f, {.body = {255, 175, 205, 255}}, cloth);
    drawUnicorn({275, 2440}, 0.5f, {.body = {160, 220, 235, 255}, .flip = true}, cloth);

    const Color yellow{255, 220, 60, 255}, orange{255, 150, 50, 255}, green{120, 235, 120, 255};
    drawOwl({275, 155}, 0.40f, {{150, 95, 60, 255}, {240, 210, 165, 255}, yellow}, cloth);
    drawOwl({410, 820}, 0.28f, {{60, 165, 165, 255}, {200, 240, 225, 255}, orange}, cloth);
    drawOwl({128, 1175}, 0.30f, {{205, 80, 95, 255}, {255, 215, 195, 255}, green}, cloth);
    drawOwl({180, 1930}, 0.32f, {{130, 90, 200, 255}, {225, 205, 250, 255}, yellow, true}, cloth);
    drawOwl({425, 2210}, 0.27f, {{225, 140, 50, 255}, {255, 235, 185, 255}, green}, cloth);

    drawFrogs(g);

    for (const auto& h : g.holes) {
        Color c = h.flash > 0 ? WHITE : h.exit == TO_SPRING ? GOLD : VIOLET;
        DrawCircleV(v2(h.pos), h.r + 3, c);
        DrawCircleV(v2(h.pos), h.r, Color{25, 20, 35, 255});
        centered(TextFormat("%d", h.points), h.pos.x, h.pos.y + h.r + 6, 10, c);
    }

    for (const auto& s : g.segments) {
        Color c = LIGHTGRAY;
        float w = 2 * WALL_R;
        switch (s.kind) {
            case Kind::Wall: break;
            case Kind::Gate: c = DARKGRAY; w = 2; break;
            case Kind::Floor: c = Color{60, 60, 60, 255}; w = 3; break;
            case Kind::Sling: c = s.flash > 0 ? WHITE : ORANGE; w = 6; break;
            case Kind::Target:
                c = s.flash > 0 ? WHITE : s.lit ? GREEN : Color{0, 90, 40, 255};
                w = 8;
                break;
        }
        DrawLineEx(v2(s.a), v2(s.b), w, c);
        if (s.kind == Kind::Wall) {  // round the joints
            DrawCircleV(v2(s.a), w / 2, c);
            DrawCircleV(v2(s.b), w / 2, c);
        }
    }

    for (const auto& b : g.bumpers) {
        if (!b.kicks) {
            DrawCircleV(v2(b.pos), b.r, LIGHTGRAY);
            continue;
        }
        bool hit = b.flash > 0;
        DrawCircleV(v2(b.pos), b.r, hit ? WHITE : MAGENTA);
        DrawCircleV(v2(b.pos), b.r - 5, hit ? PINK : BLACK);
        DrawCircleV(v2(b.pos), b.r * 0.3f, hit ? WHITE : MAGENTA);
    }

    for (const auto& f : g.flippers) {
        constexpr int N = 40;  // a tapered bar drawn as overlapping circles
        for (int i = 0; i <= N; i++) {
            float t = (float)i / N;
            DrawCircleV(v2(f.pivot + (f.tip() - f.pivot) * t), f.radius(t), SKYBLUE);
        }
        DrawCircleV(v2(f.pivot), 4, BLACK);
    }

    // Plunger head and its spring.
    float head = PLUNGER_Y + g.pull, cx = (LANE_X + 570) / 2;
    DrawRectangleRec({cx - 18, head, 36, 6}, RED);
    constexpr int COILS = 8;
    float top = head + 6, dy = (PLUNGER_Y + 90 - top) / COILS;
    for (int i = 0; i < COILS; i++) {
        float side = i % 2 ? 12.0f : -12.0f;
        DrawLineEx({cx + side, top + i * dy}, {cx - side, top + (i + 1) * dy}, 2, GRAY);
    }

    // Rails are above the table: the ball is either under or on them.
    drawTongue(g);
    if (g.onRail < 0) drawBall(g);
    for (const auto& r : g.rails) drawRail(r);
    if (g.onRail >= 0) drawBall(g);
}

static void drawHud(const Game& g) {
    DrawRectangleRec({0, 0, TABLE_W, 44}, Color{0, 0, 0, 200});
    DrawText(TextFormat("%06d", g.score), 12, 8, 30, WHITE);
    const char* high = TextFormat("HI %06d", g.highScore);
    DrawText(high, 588 - MeasureText(high, 20), 12, 20, GRAY);
    if (g.ballInLane() && g.ball.y > PLUNGER_Y - 30 && length(g.vel) < 100) {
        centered("hold SPACE, then release", 275, 490, 20, LIGHTGRAY);
        centered("LEFT / RIGHT / SPACE: flippers", 275, 516, 20, LIGHTGRAY);
        centered("R: new game    F: full screen", 275, 542, 20, LIGHTGRAY);
    }
}

// Smoothly follows the ball. The speed is limited, except when a fast ball
// would otherwise leave the view.
struct Scroll {
    float y = TABLE_H - VIEW_H;
    bool sawBall = true;

    void update(const Game& g, float dt) {
        float want = g.focus().y - VIEW_H / 2;
        y += std::clamp((want - y) * SCROLL_GAIN, -SCROLL_MAX, SCROLL_MAX) * dt;
        float lo = g.ball.y - VIEW_H + SCROLL_MARGIN, hi = g.ball.y - SCROLL_MARGIN;
        // Do not jump after a ball that has just come out somewhere else.
        if (sawBall && !g.captured()) y = std::clamp(y, lo, hi);
        y = std::clamp(y, 0.0f, TABLE_H - VIEW_H);
        sawBall = !g.captured() && g.ball.y > y && g.ball.y < y + VIEW_H;
    }
};

// Options:  --fullscreen              start in full screen (first option)
//           --demo                    the computer plays
//           --screenshot N [table]    demo for N seconds, save screenshot.png
//                                     (of the whole table), quit
int main(int argc, char** argv) {
    bool startFull = argc > 1 && !std::strcmp(argv[1], "--fullscreen");
    if (startFull) argc--, argv++;
    bool demo = argc > 1 && !std::strcmp(argv[1], "--demo");
    double shotAt = 0;
    if (argc > 2 && !std::strcmp(argv[1], "--screenshot")) demo = true, shotAt = TextToFloat(argv[2]);
    bool wholeTable = argc > 3 && !std::strcmp(argv[3], "table");

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow((int)TABLE_W, (int)VIEW_H, "Pinball");
    // Shrink the window if the view is too tall for this screen.
    if (int h = GetMonitorHeight(GetCurrentMonitor()) - 100; h > 300 && h < VIEW_H)
        SetWindowSize((int)(h * TABLE_W / VIEW_H), h);
    Fullscreen fullscreen;
    if (startFull) fullscreen.toggle();
    SetTargetFPS(120);

    {
        Sounds sounds;
        Game game;
        Bot bot;
        Scroll scroll;
        float pending = 0;
        while (!WindowShouldClose()) {
            // Space pulls the spring when the ball is in the launch lane, and
            // moves all flippers otherwise.
            bool space = IsKeyDown(KEY_SPACE), lane = game.ballInLane();
            Input in{IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A) || (space && !lane),
                     IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D) || (space && !lane),
                     IsKeyDown(KEY_DOWN) || (space && lane)};
            if (IsKeyPressed(KEY_F) || IsKeyPressed(KEY_F11)) fullscreen.toggle();
            fullscreen.update();
            if (IsKeyPressed(KEY_R)) game.newGame();
            // Fixed physics steps, whatever the frame rate.
            float dt = std::min(GetFrameTime(), 0.05f);
            for (pending += dt; pending >= STEP; pending -= STEP)
                game.step(demo ? bot.think(game) : in);
            for (const auto& e : game.events) sounds.play(e);
            game.events.clear();
            scroll.update(game, dt);

            bool all = wholeTable || IsKeyDown(KEY_TAB);  // Tab: look at the whole table
            float w = (float)GetScreenWidth(), h = (float)GetScreenHeight();
            float viewH = all ? TABLE_H : VIEW_H;
            float zoom = std::min(w / TABLE_W, h / viewH);
            Camera2D cam{{(w - TABLE_W * zoom) / 2, (h - viewH * zoom) / 2}, {0, 0}, 0, zoom};
            Camera2D scrolled = cam;
            if (!all) scrolled.target.y = scroll.y;
            BeginDrawing();
            ClearBackground(BLACK);
            BeginMode2D(scrolled);
            drawTable(game);
            EndMode2D();
            BeginMode2D(cam);
            drawHud(game);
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

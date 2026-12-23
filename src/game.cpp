#include "game.hpp"
#include <algorithm>
#include <numbers>

namespace {
constexpr float PI_F = std::numbers::pi_v<float>;
constexpr float rad(float deg) { return deg * PI_F / 180; }

// Closest point to p on segment ab, as a fraction 0..1 of the way from a to b.
float closest(Vec a, Vec b, Vec p) {
    Vec ab = b - a;
    return std::clamp(dot(p - a, ab) / dot(ab, ab), 0.0f, 1.0f);
}
}

Game::Game() {
    auto wall = [&](Vec a, Vec b, Kind k = Kind::Wall) { segments.push_back({a, b, k}); };

    // Outer walls and the arch over the top.
    wall({30, 300}, {30, 680});
    wall({570, 300}, {570, 870});
    wall({LANE_X, LANE_TOP}, {LANE_X, 870});
    constexpr int N = 48;
    auto arch = [](int i) {
        float a = PI_F + PI_F * i / N;
        return Vec{300 + 270 * std::cos(a), 300 + 270 * std::sin(a)};
    };
    for (int i = 0; i < N; i++) wall(arch(i), arch(i + 1));

    // One-way gate: lets the ball out of the launch lane but not back in.
    wall({LANE_X, LANE_TOP}, {LANE_X, 145}, Kind::Gate);
    // Deflector: sends a ball coming round the arch into the bumpers.
    wall({30, 300}, {72, 362});
    wall({72, 362}, {30, 385});
    // Slopes leading to the flippers.
    wall({30, 680}, {165, 782});
    wall({LANE_X, 680}, {385, 782});
    // Sides of the drain, below the flippers.
    wall({165, 782}, {165, 920});
    wall({385, 782}, {385, 920});

    // Slingshots; the side facing the middle kicks.
    for (int side = 0; side < 2; side++) {
        auto m = [&](float x, float y) { return Vec{side ? 550 - x : x, y}; };
        wall(m(95, 590), m(95, 668));
        wall(m(95, 668), m(150, 710));
        wall(m(95, 590), m(150, 710), Kind::Sling);
        for (float y : {425.f, 475.f, 525.f}) wall(m(35, y), m(35, y + 32), Kind::Target);
    }

    bumpers = {{{200, 290}, 32}, {{350, 290}, 32}, {{275, 400}, 32}};
    flippers[0] = {{165, 790}, rad(28), rad(-30), rad(28)};
    flippers[1] = {{385, 790}, rad(152), rad(210), rad(152)};
    newGame();
}

void Game::newGame() {
    score = 0;
    ballsLeft = BALLS_PER_GAME;
    over = false;
    for (auto& s : segments) s.lit = false;
    spawnBall();
}

void Game::spawnBall() {
    ball = {(LANE_X + 570) / 2, PLUNGER_Y - BALL_R};
    vel = {};
    stillTime = 0;
}

void Game::step(Input in) {
    for (auto& s : segments) s.flash = std::max(0.0f, s.flash - STEP);
    for (auto& b : bumpers) b.flash = std::max(0.0f, b.flash - STEP);

    moveFlipper(flippers[0], in.left, in.left && !prev.left);
    moveFlipper(flippers[1], in.right, in.right && !prev.right);
    if (over) {
        movePlunger(false);
        if (in.plunger && !prev.plunger) newGame();
        prev = in;
        return;
    }
    movePlunger(in.plunger);
    prev = in;

    vel.y += GRAVITY * STEP;
    if (float v = length(vel); v > MAX_SPEED) vel = vel * (MAX_SPEED / v);
    ball = ball + vel * STEP;

    for (auto& s : segments) collideSegment(s);
    for (auto& b : bumpers) collideBumper(b);
    for (auto& f : flippers) collideFlipper(f);
    collidePlunger();
    unstick();

    if (ball.y > TABLE_H + BALL_R) {
        ballsLeft--;
        if (ballsLeft > 0) {
            emit(Sfx::Drain);
            spawnBall();
        } else {
            emit(Sfx::GameOver);
            over = true;
        }
    }
    highScore = std::max(highScore, score);
}

// Holding pulls the head back at constant speed. On release it is a mass on a
// spring that stops dead at its rest position, throwing the ball.
void Game::movePlunger(bool held) {
    if (held) {
        plungerVel = pull < PLUNGER_TRAVEL ? PLUNGER_TRAVEL / PLUNGER_PULL_TIME : 0;
    } else if (pull > 0) {
        if (plungerVel >= 0) {
            plungerVel = 0;
            emit(Sfx::Launch, pull / PLUNGER_TRAVEL);
        }
        plungerVel -= PLUNGER_OMEGA * PLUNGER_OMEGA * pull * STEP;
    }
    pull = std::min(pull + plungerVel * STEP, PLUNGER_TRAVEL);
    if (pull <= 0) pull = plungerVel = 0;
}

void Game::collidePlunger() {
    float top = PLUNGER_Y + pull - BALL_R;
    if (ball.x < LANE_X || ball.y < top) return;
    ball.y = top;
    if (float rel = vel.y - plungerVel; rel > 0)
        vel.y = plungerVel - (rel > 60 ? 0.25f * rel : 0);
}

void Game::moveFlipper(Flipper& f, bool held, bool pressed) {
    if (pressed) emit(Sfx::Flipper);
    float goal = held ? f.up : f.rest;
    float most = (held ? FLIPPER_UP_SPEED : FLIPPER_DOWN_SPEED) * STEP;
    float delta = std::clamp(goal - f.angle, -most, most);
    f.angle += delta;
    f.omega = delta / STEP;
}

void Game::collideSegment(Segment& s) {
    Vec d = ball - (s.a + (s.b - s.a) * closest(s.a, s.b, ball));
    float dist = length(d), gap = dist - BALL_R - WALL_R;
    if (gap >= 0 || dist == 0) return;
    Vec n = d * (1 / dist);
    float vn = dot(vel, n);
    // The gate only stops a ball that is on its left and moving right.
    if (s.kind == Kind::Gate && (ball.x > s.a.x || vn >= 0)) return;

    ball = ball - n * gap;
    if (vn >= 0) return;
    vel = vel - n * ((1 + WALL_BOUNCE) * vn);

    if (s.kind == Kind::Sling && vn < -60) {
        kick(n, SLING_KICK);
        s.flash = 0.12f;
        score += 10;
        emit(Sfx::Sling);
    } else if (s.kind == Kind::Target && vn < -60) {
        hitTarget(s);
    } else if (vn < -120) {
        emit(Sfx::Wall, std::min(1.0f, -vn / 1000));
    }
}

// Send the ball away along n at least at the given speed. The random spread
// stops it from repeating the same path for ever.
void Game::kick(Vec n, float speed) {
    seed = seed * 1103515245u + 12345u;
    float r = ((seed >> 16) % 2001) / 1000.0f - 1;  // -1..1
    vel = vel + n * std::max(0.0f, speed - dot(vel, n)) + Vec{-n.y, n.x} * (r * KICK_SPREAD * speed);
}

void Game::hitTarget(Segment& s) {
    s.flash = 0.15f;
    score += s.lit ? 50 : 500;
    s.lit = true;
    bool all = std::all_of(segments.begin(), segments.end(),
                           [](const Segment& t) { return t.kind != Kind::Target || t.lit; });
    if (!all) return emit(Sfx::Target);
    score += 5000;
    emit(Sfx::Bonus);
    for (auto& t : segments)
        if (t.kind == Kind::Target) t.lit = false, t.flash = 0.8f;
}

void Game::collideBumper(Bumper& b) {
    Vec d = ball - b.pos;
    float dist = length(d);
    if (dist >= b.r + BALL_R || dist == 0) return;
    Vec n = d * (1 / dist);
    ball = b.pos + n * (b.r + BALL_R);
    float vn = dot(vel, n);
    if (vn >= 0) return;
    kick(n, std::max(BUMPER_KICK, -vn * 0.8f));
    b.flash = 0.12f;
    score += 100;
    emit(Sfx::Bumper);
}

void Game::collideFlipper(const Flipper& f) {
    float t = closest(f.pivot, f.tip(), ball);
    Vec p = f.pivot + (f.tip() - f.pivot) * t;
    Vec d = ball - p;
    float dist = length(d), gap = dist - BALL_R - Flipper::radius(t);
    if (gap >= 0 || dist == 0) return;
    Vec n = d * (1 / dist);
    ball = ball - n * gap;
    // Bounce relative to the moving surface of the flipper.
    Vec r = p - f.pivot;
    Vec surface = Vec{-r.y, r.x} * f.omega;
    float vn = dot(vel - surface, n);
    if (vn < 0) vel = vel - n * ((1 + FLIPPER_BOUNCE) * vn);
}

// Shove a ball that has come to rest anywhere but the lane or a raised flipper.
void Game::unstick() {
    bool resting = length(vel) < 15 && !ballInLane() && !prev.left && !prev.right;
    stillTime = resting ? stillTime + STEP : 0;
    if (stillTime > 1.5f) {
        vel = {ball.x < 275 ? 150.0f : -150.0f, -250};
        stillTime = 0;
    }
}

Input Bot::think(const Game& g) {
    Input in;
    if (g.over) return in;
    bool ready = g.ball.y > PLUNGER_Y - BALL_R - 2 && length(g.vel) < 30;
    if (!g.ballInLane()) {
        pullTime = 0;
    } else if (pullTime > 0 || ready) {
        if (pullTime == 0) {
            seed = seed * 1103515245u + 12345u;
            pullGoal = 0.7f + 0.3f * ((seed >> 16) % 1000) / 1000;
        }
        pullTime += STEP;
        in.plunger = pullTime < pullGoal * PLUNGER_PULL_TIME;
        if (pullTime > PLUNGER_PULL_TIME + 3) pullTime = 0;  // fell back: try again
    }
    for (int i = 0; i < 2; i++) {
        float x = i ? 550 - g.ball.x : g.ball.x;
        if (x > 185 && x < 285 && g.ball.y > 755 && g.ball.y < 830 && g.vel.y > 0) hold[i] = 0.15f;
        hold[i] = std::max(0.0f, hold[i] - STEP);
    }
    in.left = hold[0] > 0;
    in.right = hold[1] > 0;
    return in;
}

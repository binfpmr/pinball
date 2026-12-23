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

int nextRandom(unsigned& seed) {  // 0..32767
    seed = seed * 1103515245u + 12345u;
    return (seed >> 16) & 0x7fff;
}

Vec mirror(Vec v) { return {LANE_X + 30 - v.x, v.y}; }  // left half <-> right half
}

Game::Game() {
    buildTable();
    newGame();
}

void Game::buildTable() {
    auto wall = [&](Vec a, Vec b, Kind k = Kind::Wall) { segments.push_back({a, b, k}); };
    auto both = [&](Vec a, Vec b, Kind k = Kind::Wall) {  // on the left and on the right
        wall(a, b, k);
        wall(mirror(a), mirror(b), k);
    };

    // Outer walls and the arch over the top.
    wall({30, 300}, {30, 2480}, Kind::Outline);
    wall({570, 300}, {570, 2670}, Kind::Outline);
    wall({LANE_X, LANE_TOP}, {LANE_X, 2670}, Kind::Outline);
    constexpr int N = 48;
    auto arch = [](int i) {
        float a = PI_F + PI_F * i / N;
        return Vec{300 + 270 * std::cos(a), 300 + 270 * std::sin(a)};
    };
    for (int i = 0; i < N; i++) wall(arch(i), arch(i + 1), Kind::Outline);

    // One-way gate: lets the ball out of the launch lane but not back in.
    wall({LANE_X, LANE_TOP}, {LANE_X, 145}, Kind::Gate);
    // Deflector: sends a ball coming round the arch into the bumpers.
    wall({30, 300}, {72, 362});
    wall({72, 362}, {30, 385});

    // Main flippers. The tips touch, and a fixed floor just under the resting
    // flippers keeps the ball in play even when only one of them is raised.
    both({30, 2480}, {165, 2582}, Kind::Outline);
    constexpr float REST = rad(28), UP = rad(-30), LEN = 117;
    Vec pivot{165, 2590};
    flippers.push_back({pivot, LEN, 11, 7, REST, UP, true});
    flippers.push_back({mirror(pivot), LEN, 11, 7, PI_F - REST, PI_F - UP, true});
    Vec along{std::cos(REST), std::sin(REST)}, up{along.y, -along.x};
    Vec from = pivot + up * 8.5f, to = pivot + along * LEN + up * 4.5f;
    to = from + (to - from) * ((275 - from.x) / (to.x - from.x));
    both(from, to, Kind::Floor);

    // A second pair, the same size, half-way up at the sides.
    both({30, 1440}, {80, 1475});
    pivot = {80, 1483};
    flippers.push_back({pivot, LEN, 11, 7, REST, UP, false});
    flippers.push_back({mirror(pivot), LEN, 11, 7, PI_F - REST, PI_F - UP, false});

    // Slingshots; the side facing the middle kicks.
    both({95, 2390}, {95, 2468});
    both({95, 2468}, {150, 2510});
    both({95, 2390}, {150, 2510}, Kind::Sling);

    for (float y : {1120.f, 1170.f, 2225.f, 2275.f, 2325.f})
        both({35, y}, {35, y + 32}, Kind::Target);

    // Loose bars.
    both({230, 1230}, {190, 1262});
    both({205, 2100}, {225, 2130});
    wall({290, 765}, {325, 795});

    bumpers = {
        {{200, 290}, 32}, {{350, 290}, 32}, {{275, 400}, 32},
        {{170, 1010}, 20}, {{370, 1010}, 20}, {{275, 1830}, 22},
    };
    auto post = [&](float x, float y, float r) { bumpers.push_back({{x, y}, r, false}); };
    post(130, 430, 8);
    post(420, 440, 8);
    post(275, 560, 10);
    post(200, 890, 7);
    post(350, 890, 7);
    post(275, 960, 12);
    post(275, 1390, 9);
    post(205, 1750, 7);
    post(345, 1750, 7);
    post(275, 2040, 12);
    post(200, 2240, 7);
    post(350, 2240, 7);

    holes = {
        {{360, 700}, 14, 2000, 2},
        {{275, 1120}, 16, 1000, TO_SPRING},
        {{275, 1700}, 22, 500, 0},
        {{385, 1870}, 14, 2000, TO_SPRING},
    };
    // A short wall above each hole keeps falling balls out. It slopes, so that
    // the ball rolls off, towards the middle of the table.
    for (const auto& h : holes) {
        float half = h.r + 8, tilt = h.pos.x > 275 ? -8.0f : 8.0f;
        Vec mid = h.pos - Vec{0, h.r + 2 * BALL_R + 4};
        wall(mid - Vec{half, tilt}, mid + Vec{half, tilt});
    }

    frogs = {{{455, 325}}, {{195, 602}}, {{445, 1190}}, {{405, 1725}}, {{115, 2235}}, {{275, 2150}}};

    // Two ramps up from the bottom, one up from the middle flippers, and a rail
    // down the left side. Each may rise once and then fall, but never dip:
    // a ball would swing in a dip for ever.
    addRail({{120, 2130}, {98, 2000}, {90, 1800}, {115, 1600}, {190, 1400}, {300, 1290}, {405, 1315}, {450, 1400}}, 1500);
    addRail({{430, 2130}, {462, 1980}, {470, 1780}, {420, 1630}, {310, 1580}, {205, 1605}, {158, 1700}}, 1000);
    addRail({{440, 1050}, {472, 900}, {475, 680}, {420, 540}, {300, 490}, {180, 515}, {120, 580}}, 1500);
    addRail({{75, 620}, {57, 800}, {58, 1000}, {58, 1200}, {62, 1380}}, 750);
}

// Smooth curve (Catmull-Rom) through the control points.
void Game::addRail(const std::vector<Vec>& c, int points) {
    Rail r{{}, points, {}};
    int last = (int)c.size() - 1;
    for (int i = 0; i < last; i++) {
        Vec p0 = c[std::max(i - 1, 0)], p1 = c[i], p2 = c[i + 1], p3 = c[std::min(i + 2, last)];
        for (int k = 0; k < 16; k++) {
            float t = k / 16.0f;
            r.pts.push_back((p1 * 2 + (p2 - p0) * t + (p0 * 2 - p1 * 5 + p2 * 4 - p3) * (t * t) +
                             (p1 * 3 - p0 - p2 * 3 + p3) * (t * t * t)) * 0.5f);
        }
    }
    r.pts.push_back(c[last]);
    r.dist.push_back(0);
    for (size_t i = 1; i < r.pts.size(); i++)
        r.dist.push_back(r.dist.back() + length(r.pts[i] - r.pts[i - 1]));
    rails.push_back(std::move(r));
}

void Game::newGame() {
    score = 0;
    for (auto& s : segments) s.lit = false;
    for (auto& f : frogs) f.awake = 0;
    wakeFlash = 0;
    spawnBall();
}

void Game::spawnBall() {
    ball = {(LANE_X + 570) / 2, PLUNGER_Y - BALL_R};
    vel = {};
    stillTime = 0;
    inHole = onRail = inFrog = leaving = -1;
}

Vec Game::tongueTip() const {
    Vec mouth = frogs[inFrog].mouth;
    float out = frogTime < FROG_OUT_TIME ? frogTime / FROG_OUT_TIME
                                         : 1 - (frogTime - FROG_OUT_TIME) / FROG_PULL_TIME;
    return mouth + (caughtAt - mouth) * std::clamp(out, 0.0f, 1.0f);
}

Vec Game::focus() const {
    if (inFrog >= 0 && frogTime > 0.6f) {
        int n = (int)holes.size();
        return frogExit < n ? holes[frogExit].pos : rails[frogExit - n].pts[0];
    }
    if (inHole < 0 || holeTime < 0.3f) return ball;
    int exit = holes[inHole].exit;
    return exit == TO_SPRING ? Vec{545, PLUNGER_Y} : holes[exit].pos;
}

void Game::step(Input in) {
    auto fade = [](auto& items) {
        for (auto& i : items) i.flash = std::max(0.0f, i.flash - STEP);
    };
    fade(segments);
    fade(bumpers);
    fade(holes);
    fade(rails);
    wakeFlash = std::max(0.0f, wakeFlash - STEP);
    for (auto& f : frogs) f.awake = std::max(0.0f, f.awake - STEP);

    if ((in.left && !prev.left) || (in.right && !prev.right)) emit(Sfx::Flipper);
    for (size_t i = 0; i < flippers.size(); i++) moveFlipper(flippers[i], i % 2 ? in.right : in.left);
    movePlunger(in.plunger);
    prev = in;

    if (inHole >= 0) {
        moveInHole();
    } else if (inFrog >= 0) {
        moveInFrog();
    } else if (onRail >= 0) {
        moveOnRail();
    } else {
        vel.y += GRAVITY * STEP;
        if (float v = length(vel); v > MAX_SPEED) vel = vel * (MAX_SPEED / v);
        ball = ball + vel * STEP;

        for (auto& s : segments) collideSegment(s);
        for (auto& b : bumpers) collideBumper(b);
        for (auto& f : flippers) collideFlipper(f);
        for (auto& f : frogs) collideFrog(f);
        collidePlunger();
        unstick();
        enterHoles();
        if (inHole < 0) enterRails();
        if (inHole < 0 && onRail < 0) enterFrogs();

        if (ball.y > TABLE_H || ball.y < 0 || ball.x < 0 || ball.x > TABLE_W) {
            escapes++;
            spawnBall();
        }
    }
    highScore = std::max(highScore, score);
}

void Game::enterHoles() {
    for (int i = 0; i < (int)holes.size(); i++) {
        Hole& h = holes[i];
        float d = length(ball - h.pos);
        if (i == leaving) {
            if (d > h.r + BALL_R) leaving = -1;
        } else if (d < h.r - 4 && length(vel) < HOLE_MAX_SPEED) {
            inHole = i;
            holeTime = 0;
            ball = h.pos;
            vel = {};
            h.flash = HOLE_TIME;
            score += h.points;
            emit(Sfx::Hole);
            return;
        }
    }
}

void Game::moveInHole() {
    holeTime += STEP;
    if (holeTime < HOLE_TIME) return;
    int exit = holes[inHole].exit;
    if (exit == TO_SPRING) {
        emit(Sfx::Eject);
        return spawnBall();
    }
    leaveHole(exit);
}

void Game::leaveHole(int exit) {
    emit(Sfx::Eject);
    inHole = -1;
    leaving = exit;
    holes[exit].flash = 0.3f;
    ball = holes[exit].pos;
    float a = rad(50) * random();  // downwards: there is a wall above
    vel = Vec{std::sin(a), std::cos(a)} * HOLE_EJECT;
}

void Game::enterFrogs() {
    if (ballInLane() || length(vel) > FROG_MAX_SPEED) return;
    for (int i = 0; i < (int)frogs.size(); i++) {
        if (!frogs[i].hungry() || length(ball - frogs[i].mouth) > FROG_REACH) continue;
        inFrog = i;
        frogTime = 0;
        caughtAt = ball;
        vel = {};
        int exits = (int)(holes.size() + rails.size());
        frogExit = nextRandom(seed) * exits / 32768;
        score += FROG_POINTS;
        emit(Sfx::Tongue);
        return;
    }
}

void Game::moveInFrog() {
    bool before = swallowed();
    frogTime += STEP;
    if (swallowed() && !before) emit(Sfx::Croak);
    if (frogTime >= FROG_OUT_TIME) ball = tongueTip();  // stuck to the tongue
    if (frogTime < FROG_TIME) return;

    frogs[inFrog].awake = 0;
    inFrog = -1;
    int n = (int)holes.size();
    if (frogExit < n) return leaveHole(frogExit);
    // Shoot up the rail, fast enough to get over its highest point.
    onRail = frogExit - n;
    const auto& pts = rails[onRail].pts;
    float top = pts[0].y;
    for (Vec p : pts) top = std::min(top, p.y);
    railPos = 0;
    railVel = 250 + std::sqrt(2 * GRAVITY * (pts[0].y - top));
    ball = pts[0];
    emit(Sfx::Eject);
}

void Game::enterRails() {
    for (int i = 0; i < (int)rails.size(); i++) {
        const Rail& r = rails[i];
        if (length(ball - r.pts[0]) > 15) continue;
        float along = dot(vel, (r.pts[1] - r.pts[0]) * (1 / r.dist[1]));
        if (along < RAIL_MIN_SPEED) continue;
        onRail = i;
        railPos = 0;
        railVel = along;
        emit(Sfx::Rail);
        return;
    }
}

// A bead on a wire: only the part of gravity along the track matters.
void Game::moveOnRail() {
    Rail& r = rails[onRail];
    int i = (int)(std::upper_bound(r.dist.begin(), r.dist.end(), railPos) - r.dist.begin());
    i = std::clamp(i, 1, (int)r.pts.size() - 1);
    float len = r.dist[i] - r.dist[i - 1];
    Vec dir = (r.pts[i] - r.pts[i - 1]) * (1 / len);
    railVel += GRAVITY * dir.y * STEP;
    railPos += railVel * STEP;
    ball = r.pts[i - 1] + dir * (railPos - r.dist[i - 1]);
    vel = dir * railVel;
    if (railPos >= r.dist.back()) {
        score += r.points;
        r.flash = 0.5f;
        emit(Sfx::RailDone);
        onRail = -1;
    } else if (railPos < 0) {
        onRail = -1;
    }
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

void Game::moveFlipper(Flipper& f, bool held) {
    float goal = held ? f.up : f.rest;
    float most = (held ? FLIPPER_UP_SPEED : FLIPPER_DOWN_SPEED) * STEP;
    float delta = std::clamp(goal - f.angle, -most, most);
    f.angle += delta;
    f.omega = delta / STEP;
}

void Game::collideSegment(Segment& s) {
    constexpr float REACH = BALL_R + WALL_R;
    if (ball.y < std::min(s.a.y, s.b.y) - REACH || ball.y > std::max(s.a.y, s.b.y) + REACH) return;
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

void Game::hitTarget(Segment& s) {
    s.flash = 0.15f;
    score += s.lit ? 50 : 500;
    s.lit = true;
    bool all = std::all_of(segments.begin(), segments.end(),
                           [](const Segment& t) { return t.kind != Kind::Target || t.lit; });
    if (!all) return emit(Sfx::Target);
    score += 10000;
    emit(Sfx::Bonus);
    for (auto& t : segments)
        if (t.kind == Kind::Target) t.lit = false, t.flash = 0.8f;
}

float Game::random() { return nextRandom(seed) / 16383.5f - 1; }

// Send the ball away along n at least at the given speed. The random spread
// stops it from repeating the same path for ever.
void Game::kick(Vec n, float speed) {
    vel = vel + n * std::max(0.0f, speed - dot(vel, n)) + Vec{-n.y, n.x} * (random() * KICK_SPREAD * speed);
}

void Game::collideBumper(Bumper& b) {
    Vec d = ball - b.pos;
    float dist = length(d);
    if (dist >= b.r + BALL_R || dist == 0) return;
    Vec n = d * (1 / dist);
    ball = b.pos + n * (b.r + BALL_R);
    float vn = dot(vel, n);
    if (vn >= 0) return;
    if (b.kicks) {
        kick(n, std::max(BUMPER_KICK, -vn * 0.8f));
        b.flash = 0.12f;
        score += 100;
        emit(Sfx::Bumper);
    } else {
        vel = vel - n * ((1 + WALL_BOUNCE) * vn);
        if (vn < -120) emit(Sfx::Wall, std::min(1.0f, -vn / 1000));
    }
}

void Game::collideFlipper(const Flipper& f) {
    float t = closest(f.pivot, f.tip(), ball);
    Vec p = f.pivot + (f.tip() - f.pivot) * t;
    Vec d = ball - p;
    float dist = length(d), gap = dist - BALL_R - f.radius(t);
    if (gap >= 0 || dist == 0) return;
    Vec n = d * (1 / dist);
    // A ball under a raised main flipper lies on the floor; the flipper passes
    // over it on its way down instead of squashing it.
    if (f.overFloor && (n.y > 0 || gap < -6)) return;
    ball = ball - n * gap;
    // Bounce relative to the moving surface of the flipper.
    Vec r = p - f.pivot;
    Vec surface = Vec{-r.y, r.x} * f.omega;
    float vn = dot(vel - surface, n);
    if (vn < 0) vel = vel - n * ((1 + FLIPPER_BOUNCE) * vn);
}

// Only a strong, head-on hit bounces off a frog, and that wakes all of them.
void Game::collideFrog(const Frog& f) {
    Vec d = ball - f.body();
    float dist = length(d), gap = dist - BALL_R - FROG_R;
    // A slow ball may speed up while passing through: only react at the edge.
    if (gap >= 0 || gap < -6) return;
    Vec n = d * (1 / dist);
    float vn = dot(vel, n);
    if (-vn < FROG_WAKE_SPEED) return;
    ball = ball - n * gap;
    vel = vel - n * ((1 + FROG_BOUNCE) * vn);
    emit(Sfx::Croak);
    // Hits while any frog is awake do not make it last longer.
    if (std::any_of(frogs.begin(), frogs.end(), [](const Frog& o) { return o.awake > 0; })) return;
    for (auto& each : frogs) each.awake = FROG_AWAKE;
    score += FROG_WAKE_POINTS;
    wakeFlash = WAKE_FLASH;
}

// Shove a ball that has come to rest anywhere but on the plunger or flippers.
void Game::unstick() {
    bool resting = length(vel) < 15 && !ballInLane() && ball.y < 2560 && !prev.left && !prev.right;
    stillTime = resting ? stillTime + STEP : 0;
    if (stillTime > 1.5f) {
        vel = {random() * 200, -250};
        stillTime = 0;
    }
}

Input Bot::think(const Game& g) {
    Input in;
    bool ready = g.ball.y > PLUNGER_Y - BALL_R - 2 && length(g.vel) < 30;
    if (!g.ballInLane()) {
        pullTime = 0;
    } else if (pullTime > 0 || ready) {
        if (pullTime == 0) pullGoal = 0.85f + 0.15f * nextRandom(seed) / 32768;
        pullTime += STEP;
        in.plunger = pullTime < pullGoal * PLUNGER_PULL_TIME;
        if (pullTime > PLUNGER_PULL_TIME + 6) pullTime = 0;  // fell back: try again
    }
    for (int i = 0; i < 2; i++) {
        hold[i] -= STEP;
        float x = i ? mirror(g.ball).x : g.ball.x;
        bool low = g.ball.y > 2575 && x > reach[i] && x < 290;
        bool mid = g.ball.y > 1465 && g.ball.y < 1530 && x > 110 && x < 190;
        if ((low || mid) && g.vel.y > -50 && hold[i] < -0.25f) {
            hold[i] = 0.15f;
            reach[i] = 195 + 85.0f * nextRandom(seed) / 32768;  // vary the next shot
        }
    }
    in.left = hold[0] > 0;
    in.right = hold[1] > 0;
    return in;
}

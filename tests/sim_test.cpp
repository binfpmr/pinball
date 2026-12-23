// Plays the game without a window and checks that the physics stays sane.
#include "game.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#define CHECK(c) do { if (!(c)) { std::printf("FAILED line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)

static void run(Game& g, float seconds, Input in) {
    for (int i = 0; i < seconds / STEP; i++) g.step(in);
}

static bool leavesLane(float pullFraction) {
    Game g;
    run(g, 0.5f, {});
    CHECK(g.ballInLane());
    run(g, pullFraction * PLUNGER_PULL_TIME, {.plunger = true});
    for (int i = 0; i < 8 / STEP; i++) {
        g.step({});
        if (g.ball.x < LANE_X) return true;
    }
    CHECK(length(g.vel) < 30);  // fell back and settled on the plunger
    return false;
}

static void checkBall(const Game& g) {
    CHECK(std::isfinite(g.ball.x) && std::isfinite(g.ball.y));
    CHECK(g.ball.x > 30 && g.ball.x < 570 && g.ball.y > 30);
    CHECK(g.escapes == 0);
    if (g.ball.x < LANE_X) CHECK(g.ball.y < 2645);  // never below the flippers
}

// Drop balls on the main flippers while hammering the buttons in every pattern.
static void checkFloor() {
    unsigned seed = 7;
    auto rnd = [&](int n) { seed = seed * 1103515245u + 12345u; return (int)((seed >> 16) % n); };
    for (int n = 0; n < 300; n++) {
        Game g;
        g.ball = {175.0f + rnd(200), 2520};
        g.vel = {rnd(1600) - 800.0f, (float)rnd(1500)};
        Input in;
        for (int i = 0; i < 5 / STEP; i++) {
            if (rnd(100) == 0) in.left = !in.left;
            if (rnd(100) == 0) in.right = !in.right;
            g.step(in);
            checkBall(g);
        }
    }
}

static int awakeFrogs(const Game& g) {
    return (int)std::count_if(g.frogs.begin(), g.frogs.end(), [](const Frog& f) { return f.awake > 0; });
}

static void checkFrogs() {
    const int all = (int)Game().frogs.size();
    for (int i = 0; i < all; i++) {
        {   // Asleep: a slow ball passes through and nobody wakes.
            Game g;
            Vec mouth = g.frogs[i].mouth;
            g.ball = mouth + Vec{0, -45};
            g.vel = {0, 250};
            for (int k = 0; k < 1 / STEP && g.ball.y < mouth.y + 40; k++) {
                g.step({});
                CHECK(g.inFrog < 0 && awakeFrogs(g) == 0);
            }
            CHECK(g.ball.y >= mouth.y + 40);
        }
        {   // A fast ball bounces off and wakes all of them for a while.
            Game g;
            g.ball = g.frogs[i].mouth + Vec{0, -45};
            g.vel = {0, FROG_WAKE_SPEED + 100};
            for (int k = 0; k < 0.1f / STEP && awakeFrogs(g) == 0; k++) g.step({});
            CHECK(g.vel.y < 0 && g.inFrog < 0 && awakeFrogs(g) == all);
            CHECK(g.wakeFlash > 0);
            g.ball = {545, PLUNGER_Y - BALL_R};
            g.vel = {};
            run(g, FROG_AWAKE - 1, {});
            CHECK(awakeFrogs(g) == all);
            run(g, 1.1f, {});
            CHECK(awakeFrogs(g) == 0);
        }
        {   // Awake: eats a ball next to it, which turns up elsewhere.
            Game g;
            for (auto& f : g.frogs) f.awake = FROG_AWAKE / 2;
            Vec mouth = g.frogs[i].mouth;
            g.ball = mouth + Vec{0, -35};
            g.step({});
            CHECK(g.inFrog == i);
            run(g, FROG_TIME + 0.02f, {});
            CHECK(!g.captured() && length(g.ball - mouth) > 70);
            CHECK(g.frogs[i].awake == 0 && awakeFrogs(g) == all - 1);
        }
    }
}

static void checkRails() {
    for (const auto& r : Game().rails) {
        bool falling = false;
        for (size_t i = 1; i < r.pts.size(); i++) {
            float dy = r.pts[i].y - r.pts[i - 1].y;
            if (dy > 0.01f) falling = true;
            CHECK(!falling || dy > -0.01f);  // no dips
        }
    }
}

// Usage: sim_test [first seed] [number of games]
int main(int argc, char** argv) {
    const int first = argc > 1 ? std::atoi(argv[1]) : 1;
    const int GAMES = argc > 2 ? std::atoi(argv[2]) : 50;
    constexpr float SECONDS = 180;  // the ball never drains, so stop by time

    CHECK(!leavesLane(0.3f));
    CHECK(leavesLane(0.9f));
    CHECK(leavesLane(1.0f));
    checkRails();
    checkFloor();
    checkFrogs();

    int hits[(int)Sfx::Count] = {}, hole[16] = {}, railIn[16] = {}, railDone[16] = {}, frog[16] = {};
    double total = 0, awakeTime = 0;
    float topSpeed = 0, longestQuiet = 0;
    for (int n = first; n < first + GAMES; n++) {
        Game g;
        Bot bot;
        bot.seed = n * 7919;
        float quiet = 0;
        for (int i = 0; i < SECONDS / STEP; i++) {
            int wasIn = g.inHole, wasOn = g.onRail, wasEaten = g.inFrog, score = g.score;
            g.step(bot.think(g));
            checkBall(g);
            awakeTime += awakeFrogs(g) > 0 ? STEP : 0;
            if (g.inHole >= 0 && wasIn < 0) hole[g.inHole]++;
            if (g.inFrog >= 0 && wasEaten < 0) frog[g.inFrog]++;
            if (g.onRail >= 0 && wasOn < 0) railIn[g.onRail]++;
            if (g.onRail < 0 && wasOn >= 0 && g.score > score) railDone[wasOn]++;
            for (auto& e : g.events) hits[(int)e.sfx]++;
            g.events.clear();
            topSpeed = std::max(topSpeed, length(g.vel));
            quiet = g.score > score ? 0 : quiet + STEP;
            longestQuiet = std::max(longestQuiet, quiet);
        }
        total += g.score;
    }
    std::printf("%d games: average score %.0f, top speed %.0f, longest time without scoring %.0f s\n",
                GAMES, total / GAMES, topSpeed, longestQuiet);
    std::printf("per game: bumper %.1f, sling %.1f, target %.1f, bonus %.2f\n",
                hits[(int)Sfx::Bumper] / (double)GAMES, hits[(int)Sfx::Sling] / (double)GAMES,
                hits[(int)Sfx::Target] / (double)GAMES, hits[(int)Sfx::Bonus] / (double)GAMES);
    Game g;
    std::printf("holes:");
    for (size_t i = 0; i < g.holes.size(); i++) std::printf(" %d", hole[i]);
    std::printf("; rails done/entered:");
    for (size_t i = 0; i < g.rails.size(); i++) std::printf(" %d/%d", railDone[i], railIn[i]);
    std::printf("; frogs:");
    for (size_t i = 0; i < g.frogs.size(); i++) std::printf(" %d", frog[i]);
    std::printf("; awake %.0f%% of the time\n", 100 * awakeTime / GAMES / SECONDS);
    // Some frogs are hard to reach, so only the total counts here; checkFrogs()
    // tests each of them.
    int meals = 0;
    for (int n : frog) meals += n;
    CHECK(meals > GAMES);
    for (size_t i = 0; i < g.holes.size(); i++) CHECK(hole[i] > 0);
    for (size_t i = 0; i < g.rails.size(); i++) CHECK(railDone[i] > 0);
    CHECK(longestQuiet < 60);  // nowhere to get stuck
}

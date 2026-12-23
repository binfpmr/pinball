// Plays the game without a window and checks that the physics stays sane.
#include "game.hpp"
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
    for (int i = 0; i < 3 / STEP; i++) {
        g.step({});
        if (g.ball.x < LANE_X) return true;
    }
    CHECK(length(g.vel) < 30);  // fell back and settled on the plunger
    return false;
}

// Usage: sim_test [first seed] [number of games]
int main(int argc, char** argv) {
    const int first = argc > 1 ? std::atoi(argv[1]) : 1;
    const int GAMES = argc > 2 ? std::atoi(argv[2]) : 50;
    CHECK(!leavesLane(0.3f));
    CHECK(leavesLane(0.8f));
    CHECK(leavesLane(1.0f));

    int hits[(int)Sfx::Count] = {};
    double total = 0, totalTime = 0;
    float topSpeed = 0, highest = TABLE_H;
    for (int n = first; n < first + GAMES; n++) {
        Game g;
        Bot bot;
        bot.seed = n * 7919;
        float t = 0;
        bool flipped = false;
        while (!g.over) {
            g.step(bot.think(g));
            t += STEP;
            CHECK(std::isfinite(g.ball.x) && std::isfinite(g.ball.y));
            CHECK(g.ball.x > 30 && g.ball.x < 570 && g.ball.y > 30);
            CHECK(t < 3600);  // a ball stuck for ever would trip this
            for (auto& e : g.events) hits[(int)e.sfx]++;
            g.events.clear();
            topSpeed = std::fmax(topSpeed, length(g.vel));
            // How high do flipper shots get?
            if (g.ball.y > 740 && g.ball.x < LANE_X) flipped = true;
            if (g.ballInLane()) flipped = false;
            if (flipped) highest = std::fmin(highest, g.ball.y);
        }
        total += g.score;
        totalTime += t;
    }
    CHECK(hits[(int)Sfx::Bumper] && hits[(int)Sfx::Sling] && hits[(int)Sfx::Target]);
    CHECK(highest < 300);  // flippers can reach the bumpers
    std::printf("%d games ok: average score %.0f, %.0f s per game, top speed %.0f, flipper shots reach y=%.0f\n",
                GAMES, total / GAMES, totalTime / GAMES, topSpeed, highest);
    std::printf("per game: bumper %.1f, sling %.1f, target %.1f, bonus %.2f, wall %.1f\n",
                hits[2] / (double)GAMES, hits[3] / (double)GAMES, hits[4] / (double)GAMES,
                hits[5] / (double)GAMES, hits[1] / (double)GAMES);
}

// Pinball rules and physics. Units are pixels and seconds, y points down.
#pragma once
#include <cmath>
#include <vector>

struct Vec {
    float x = 0, y = 0;
    Vec operator+(Vec o) const { return {x + o.x, y + o.y}; }
    Vec operator-(Vec o) const { return {x - o.x, y - o.y}; }
    Vec operator*(float s) const { return {x * s, y * s}; }
};
inline float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y; }
inline float length(Vec a) { return std::sqrt(dot(a, a)); }

// --- Tuning: change these to alter the feel of the table ---------------------
constexpr float TABLE_W = 600, TABLE_H = 900;
constexpr float STEP = 1.0f / 960;         // fixed physics step
constexpr float GRAVITY = 900;
constexpr float MAX_SPEED = 2200;          // about 2.3 px per step: no tunnelling
constexpr float BALL_R = 10;
constexpr float WALL_R = 2;                // half thickness of walls
constexpr float WALL_BOUNCE = 0.5f;
constexpr float BUMPER_KICK = 650, SLING_KICK = 600;
constexpr float KICK_SPREAD = 0.15f;       // random sideways part of each kick
constexpr float FLIPPER_LEN = 88, FLIPPER_BOUNCE = 0.3f;
constexpr float FLIPPER_UP_SPEED = 14, FLIPPER_DOWN_SPEED = 10;  // rad/s
constexpr float LANE_X = 520;              // wall between playfield and launch lane
constexpr float LANE_TOP = 250;
constexpr float PLUNGER_Y = 780;           // plunger head at rest
constexpr float PLUNGER_TRAVEL = 60;
constexpr float PLUNGER_PULL_TIME = 0.9f;  // seconds to pull all the way back
constexpr float PLUNGER_OMEGA = 29;        // sqrt(k/m); launch speed = omega * pull
constexpr int BALLS_PER_GAME = 3;
// -----------------------------------------------------------------------------

enum class Kind { Wall, Sling, Target, Gate };

struct Segment {
    Vec a, b;
    Kind kind = Kind::Wall;
    bool lit = false;   // targets only
    float flash = 0;    // seconds of highlight left, for drawing
};

struct Bumper {
    Vec pos;
    float r;
    float flash = 0;
};

struct Flipper {
    Vec pivot;
    float rest, up;     // angles in radians
    float angle, omega = 0;
    Vec tip() const { return pivot + Vec{std::cos(angle), std::sin(angle)} * FLIPPER_LEN; }
    // Thicker at the pivot than at the tip; t goes from 0 to 1.
    static float radius(float t) { return 11 - 4 * t; }
};

struct Input {
    bool left = false, right = false, plunger = false;
};

enum class Sfx { Flipper, Wall, Bumper, Sling, Target, Bonus, Launch, Drain, GameOver, Count };

struct Event {
    Sfx sfx;
    float strength;     // 0..1
};

class Game {
public:
    Game();
    void step(Input in);    // advance by STEP seconds
    bool ballInLane() const { return ball.x > LANE_X && ball.y > LANE_TOP; }

    Vec ball, vel;
    std::vector<Segment> segments;
    std::vector<Bumper> bumpers;
    Flipper flippers[2];
    float pull = 0;         // plunger offset from rest, 0..PLUNGER_TRAVEL
    int score = 0, highScore = 0, ballsLeft = BALLS_PER_GAME;
    bool over = false;
    std::vector<Event> events;  // sounds to play; the caller clears it

private:
    void newGame();
    void spawnBall();
    void movePlunger(bool held);
    void moveFlipper(Flipper& f, bool held, bool pressed);
    void collidePlunger();
    void collideSegment(Segment& s);
    void collideBumper(Bumper& b);
    void collideFlipper(const Flipper& f);
    void hitTarget(Segment& s);
    void unstick();
    void kick(Vec n, float speed);
    void emit(Sfx s, float strength = 1) { events.push_back({s, strength}); }

    float plungerVel = 0;
    float stillTime = 0;
    unsigned seed = 1;
    Input prev;
};

// Simple computer player, used by the tests and by --demo.
struct Bot {
    float pullTime = 0, pullGoal = 0.8f;
    float hold[2] = {0, 0};
    unsigned seed = 1;
    Input think(const Game& g);
};

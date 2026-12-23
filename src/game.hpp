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
constexpr float TABLE_W = 600, TABLE_H = 2700;
constexpr float STEP = 1.0f / 960;         // fixed physics step
constexpr float GRAVITY = 450;
constexpr float MAX_SPEED = 2200;          // about 2.3 px per step: no tunnelling
constexpr float BALL_R = 10;
constexpr float WALL_R = 2;                // half thickness of walls
constexpr float WALL_BOUNCE = 0.5f;
constexpr float BUMPER_KICK = 650, SLING_KICK = 600;
constexpr float KICK_SPREAD = 0.15f;       // random sideways part of each kick
constexpr float FLIPPER_BOUNCE = 0.3f;
constexpr float FLIPPER_UP_SPEED = 14, FLIPPER_DOWN_SPEED = 10;  // rad/s
constexpr float LANE_X = 520;              // wall between playfield and launch lane
constexpr float LANE_TOP = 250;
constexpr float PLUNGER_Y = 2580;          // plunger head at rest
constexpr float PLUNGER_TRAVEL = 60;
constexpr float PLUNGER_PULL_TIME = 0.9f;  // seconds to pull all the way back
constexpr float PLUNGER_OMEGA = 31;        // sqrt(k/m); launch speed = omega * pull
constexpr float HOLE_MAX_SPEED = 900;      // a faster ball skips over a hole
constexpr float HOLE_TIME = 1.2f;          // seconds spent inside a hole
constexpr float HOLE_EJECT = 550;
constexpr float FROG_REACH = 48;           // how far a tongue goes
constexpr float FROG_MAX_SPEED = 800;      // a faster ball gets away
constexpr float FROG_OUT_TIME = 0.08f, FROG_PULL_TIME = 0.2f;  // tongue out and back
constexpr float FROG_TIME = 1.5f;          // from the catch until the ball comes out
constexpr float FROG_AWAKE = 15;           // seconds awake after a strong hit
constexpr float WAKE_FLASH = 1.6f;         // the outline flashes when frogs wake up
constexpr float FROG_STARTLED = 0.8f;      // just woken, does not eat yet
constexpr float FROG_WAKE_SPEED = 1300;    // head-on speed; a weaker hit passes through
constexpr float FROG_R = 26, FROG_BOUNCE = 0.8f;
constexpr int FROG_POINTS = 400, FROG_WAKE_POINTS = 100;
constexpr float RAIL_MIN_SPEED = 150;      // needed to enter a rail
// -----------------------------------------------------------------------------

enum class Kind { Wall, Outline, Sling, Target, Gate, Floor };

struct Segment {
    Vec a, b;
    Kind kind = Kind::Wall;
    bool lit = false;   // targets only
    float flash = 0;    // seconds of highlight left, for drawing
};

struct Bumper {
    Vec pos;
    float r;
    bool kicks = true;  // false: a plain post
    float flash = 0;
};

struct Flipper {
    Vec pivot;
    float len, r0, r1;  // length, radius at the pivot and at the tip
    float rest, up;     // angles in radians
    bool overFloor;     // main flippers: the floor below holds the ball
    float angle = rest, omega = 0;
    Vec tip() const { return pivot + Vec{std::cos(angle), std::sin(angle)} * len; }
    float radius(float t) const { return r0 + (r1 - r0) * t; }
};

constexpr int TO_SPRING = -1;

struct Hole {
    Vec pos;
    float r;
    int points;
    int exit;           // index of the hole it comes out of, or TO_SPRING
    float flash = 0;
};

// A raised track. The ball enters at the start, slides along it above
// everything else, and leaves at the end, or rolls back if it is too slow.
struct Rail {
    std::vector<Vec> pts;
    int points;
    std::vector<float> dist;  // distance along the track of each point
    float flash = 0;
};

// Sleeps until a ball hits any of the frogs hard. While awake, it catches a
// ball near its mouth and sends it to a random hole or rail, then sleeps again.
struct Frog {
    Vec mouth;
    float awake = 0;    // seconds until it falls asleep
    Vec body() const { return mouth + Vec{0, 8}; }
    bool hungry() const { return awake > 0 && awake < FROG_AWAKE - FROG_STARTLED; }
};

struct Input {
    bool left = false, right = false, plunger = false;
};

enum class Sfx { Flipper, Wall, Bumper, Sling, Target, Bonus, Launch, Hole, Eject, Rail, RailDone, Tongue, Croak, Count };

struct Event {
    Sfx sfx;
    float strength;     // 0..1
};

class Game {
public:
    Game();
    void newGame();
    void step(Input in);    // advance by STEP seconds
    bool ballInLane() const { return ball.x > LANE_X && ball.y > LANE_TOP; }
    bool captured() const { return inHole >= 0 || inFrog >= 0; }
    bool swallowed() const { return inFrog >= 0 && frogTime > FROG_OUT_TIME + FROG_PULL_TIME; }
    Vec tongueTip() const;  // valid while inFrog >= 0
    Vec focus() const;      // what the camera should look at

    Vec ball, vel;
    std::vector<Segment> segments;
    std::vector<Bumper> bumpers;
    std::vector<Flipper> flippers;  // even index: left button, odd: right
    std::vector<Hole> holes;
    std::vector<Rail> rails;
    std::vector<Frog> frogs;
    int inHole = -1, onRail = -1, inFrog = -1;  // index, or -1
    float frogTime = 0;             // seconds since the tongue shot out
    float holeTime = 0;             // seconds since the ball went in
    float pull = 0;                 // plunger offset from rest, 0..PLUNGER_TRAVEL
    float wakeFlash = 0;            // seconds of outline flashing left
    int score = 0, highScore = 0;
    int escapes = 0;                // times the ball left the table; should stay 0
    std::vector<Event> events;      // sounds to play; the caller clears it

private:
    void buildTable();
    void addRail(const std::vector<Vec>& control, int points);
    void spawnBall();
    void movePlunger(bool held);
    void moveFlipper(Flipper& f, bool held);
    void moveInHole();
    void moveInFrog();
    void leaveHole(int i);
    void moveOnRail();
    void collidePlunger();
    void collideSegment(Segment& s);
    void collideBumper(Bumper& b);
    void collideFlipper(const Flipper& f);
    void collideFrog(const Frog& f);
    void enterHoles();
    void enterRails();
    void enterFrogs();
    void hitTarget(Segment& s);
    void unstick();
    void kick(Vec n, float speed);
    float random();         // -1..1
    void emit(Sfx s, float strength = 1) { events.push_back({s, strength}); }

    float plungerVel = 0;
    float stillTime = 0;
    float railPos = 0, railVel = 0;
    Vec caughtAt;           // where the tongue got the ball
    int frogExit = 0;       // hole index, or number of holes + rail index
    int leaving = -1;       // hole the ball was just ejected from
    unsigned seed = 1;
    Input prev;
};

// Simple computer player, used by the tests and by --demo.
struct Bot {
    float pullTime = 0, pullGoal = 0.9f;
    float hold[2] = {0, 0}, reach[2] = {240, 240};
    unsigned seed = 1;
    Input think(const Game& g);
};

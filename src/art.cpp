#include "art.hpp"
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace {
using Points = std::vector<Vector2>;

float cross(Vector2 a, Vector2 b, Vector2 c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

Color mix(Color a, Color b, float t) {
    auto m = [t](int x, int y) { return (unsigned char)(x + (y - x) * t); };
    return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), 255};
}

// Catmull-Rom curve through the points.
Points smooth(const Points& c, bool closed, int steps) {
    Points out;
    int n = (int)c.size();
    auto at = [&](int i) { return closed ? c[(i + n) % n] : c[std::clamp(i, 0, n - 1)]; };
    for (int i = 0; i < (closed ? n : n - 1); i++) {
        Vector2 a = at(i - 1), b = at(i), d = at(i + 1), e = at(i + 2);
        for (int k = 0; k < steps; k++) {
            float t = (float)k / steps;
            auto f = [t](float p0, float p1, float p2, float p3) {
                return 0.5f * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t +
                               (3 * p1 - p0 - 3 * p2 + p3) * t * t * t);
            };
            out.push_back({f(a.x, b.x, d.x, e.x), f(a.y, b.y, d.y, e.y)});
        }
    }
    if (!closed) out.push_back(c.back());
    return out;
}

// Cuts a simple polygon, listed clockwise on screen, into triangles (three
// points each) by ear clipping.
Points triangulate(Points p) {
    Points out;
    while (p.size() >= 3) {
        size_t n = p.size(), ear = n;
        for (size_t i = 0; i < n && ear == n; i++) {
            Vector2 a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n];
            if (cross(a, b, c) <= 0) continue;
            bool empty = true;
            for (size_t j = 0; j < n && empty; j++) {
                if (j == i || j == (i + 1) % n || j == (i + n - 1) % n) continue;
                empty = !(cross(a, b, p[j]) >= 0 && cross(b, c, p[j]) >= 0 && cross(c, a, p[j]) >= 0);
            }
            if (empty) ear = i;
        }
        if (ear == n) break;
        out.insert(out.end(), {p[(ear + n - 1) % n], p[ear], p[(ear + 1) % n]});
        p.erase(p.begin() + (long)ear);
    }
    return out;
}

// Draws in picture coordinates: 0..300, y down, facing right.
struct Pen {
    Vector2 center;
    float scale;
    bool flip;
    Color background;
    float fade = 0.25f;  // how much of the background shows through

    Vector2 map(Vector2 p) const {
        float x = (p.x - 150) * scale;
        return {center.x + (flip ? -x : x), center.y + (p.y - 150) * scale};
    }
    Color tone(Color c) const { return mix(c, background, fade); }

    void circle(Vector2 p, float r, Color c) const { DrawCircleV(map(p), r * scale, tone(c)); }
    void line(Vector2 a, Vector2 b, float w, Color c) const { DrawLineEx(map(a), map(b), w * scale, tone(c)); }
    void triangle(Vector2 a, Vector2 b, Vector2 c, Color col) const {
        a = map(a), b = map(b), c = map(c);
        if (cross(a, b, c) > 0) std::swap(b, c);  // raylib wants one winding
        DrawTriangle(a, b, c, tone(col));
    }
    void triangles(const Points& t, Color c) const {
        for (size_t i = 0; i + 2 < t.size(); i += 3) triangle(t[i], t[i + 1], t[i + 2], c);
    }
    void ellipse(Vector2 p, float rx, float ry, Color c) const {
        constexpr int N = 32;
        auto at = [&](int i) {
            float a = 2 * PI * i / N;
            return Vector2{p.x + rx * std::cos(a), p.y + ry * std::sin(a)};
        };
        for (int i = 0; i < N; i++) triangle(p, at(i), at(i + 1), c);
    }
    // A curved stroke whose radius goes from r0 to r1.
    void stroke(const Points& control, float r0, float r1, Color c) const {
        Points p = smooth(control, false, 14);
        for (size_t i = 0; i < p.size(); i++) circle(p[i], r0 + (r1 - r0) * i / (p.size() - 1), c);
    }
    void leg(Vector2 hip, Vector2 knee, Vector2 foot, Color body, Color hoof) const {
        stroke({hip, knee, foot}, 15, 6.5f, body);
        float dx = foot.x - knee.x, dy = foot.y - knee.y, l = std::sqrt(dx * dx + dy * dy);
        dx /= l, dy /= l;
        auto at = [&](float along, float side) {
            return Vector2{foot.x + dx * along - dy * side, foot.y + dy * along + dx * side};
        };
        Vector2 a = at(0, -7), b = at(0, 7), c = at(13, 10), d = at(13, -10);
        triangle(a, b, c, hoof);
        triangle(a, c, d, hoof);
    }
};

const Color RAINBOW[] = {{255, 70, 90, 255}, {255, 150, 40, 255}, {255, 225, 60, 255},
                         {70, 215, 110, 255}, {60, 160, 255, 255}, {180, 90, 255, 255}};

void drawHorn(const Pen& pen, float len, bool ball) {
    // From the forehead, pointing up and forwards.
    const Vector2 base{221, 84}, dir{0.60f, -0.80f}, side{0.80f, 0.60f};
    auto at = [&](float along, float across) {
        return Vector2{base.x + dir.x * along + side.x * across, base.y + dir.y * along + side.y * across};
    };
    const float half = 8;
    const Color gold{255, 205, 70, 255}, dark{205, 130, 30, 255};
    pen.triangle(at(0, -half), at(0, half), at(len, 0), gold);
    for (float s = 8; s < len - 8; s += 11) {  // spiral grooves
        float w0 = half * (1 - s / len), w1 = half * (1 - (s + 6) / len);
        pen.line(at(s, -w0), at(s + 6, w1), 2, dark);
    }
    if (!ball) return;

    // The ball hides the middle of the horn; the tip sticks out beyond it.
    const float where = len * 0.52f, r = 18;
    const Color outline{60, 60, 90, 255};
    pen.circle(at(where, 0), r + 2, outline);
    pen.circle(at(where, 0), r, {215, 220, 235, 255});
    pen.circle(at(where + 6, -6), r * 0.35f, WHITE);
    // Cracks around the point where the horn comes out.
    Vector2 out = at(where + r - 3, 0);
    for (auto [a, b] : {std::pair{-7.f, -9.f}, {-13.f, -4.f}, {-13.f, 5.f}, {-7.f, 10.f}}) {
        Vector2 mid = at(where + r - 3 + a * 0.5f, b * 0.8f);
        pen.line(out, mid, 2, outline);
        pen.line(mid, at(where + r - 3 + a, b), 1.5f, outline);
    }
    // Splinters flying off.
    for (float b : {-15.f, -8.f, 8.f, 15.f})
        pen.line(at(where + r + 6, b), at(where + r + 14, b * 1.5f), 2.5f, {255, 240, 150, 255});
}
}

void drawUnicorn(Vector2 center, float scale, const UnicornStyle& style, Color background) {
    // Head, neck and trunk in one outline, clockwise from between the ears.
    static const Points outline = smooth({
        {205, 72}, {222, 84}, {242, 108}, {259, 128}, {263, 142}, {250, 151}, {232, 145}, {216, 138},
        {206, 146}, {203, 165}, {207, 188}, {196, 209}, {170, 217}, {130, 212}, {95, 215}, {68, 206},
        {55, 180}, {68, 158}, {100, 151}, {138, 150}, {160, 126}, {174, 95}, {189, 76}}, true, 6);
    static const Points trunk = triangulate(outline);

    const Pen pen{center, scale, style.flip, background};
    const Color body = style.body;
    const Color shade = mix(body, {60, 40, 110, 255}, 0.35f);
    const Color edge = mix(body, {40, 20, 80, 255}, 0.65f);
    const Color hoof{255, 190, 60, 255};

    // Tail, then the two far legs, then everything nearer.
    for (int i = 0; i < 6; i++) {
        float k = (float)i;
        pen.stroke({{60, 168 + k * 2}, {34 - k * 2 + 6, 158 + k * 8}, {22 + k * 3, 195 + k * 8},
                    {30 + k * 4, 225 + k * 7}, {8 + k * 6, 252 + k * 6}}, 5.5f, 2, RAINBOW[i]);
    }
    pen.leg({180, 196}, {192, 240}, {186, 282}, shade, hoof);
    pen.leg({92, 196}, {98, 240}, {110, 280}, shade, hoof);

    pen.triangles(trunk, body);
    for (size_t i = 0; i < outline.size(); i++)
        pen.line(outline[i], outline[(i + 1) % outline.size()], 2.5f, edge);
    pen.leg({190, 194}, {228, 214}, {218, 250}, body, hoof);
    pen.leg({76, 188}, {60, 238}, {72, 282}, body, hoof);

    // Star on the hip.
    for (int i = 0; i < 5; i++) {
        auto at = [&](float turn, float r) {
            float a = 2 * PI * turn / 5 - PI / 2;
            return Vector2{88 + r * std::cos(a), 180 + r * std::sin(a)};
        };
        float k = (float)i;
        pen.triangle(at(k, 14), at(k + 0.5f, 6), at(k - 0.5f, 6), RAINBOW[2]);
        pen.triangle({88, 180}, at(k + 0.5f, 6), at(k - 0.5f, 6), RAINBOW[2]);
    }

    // Ear, horn, mane.
    pen.triangle({194, 78}, {211, 76}, {200, 48}, edge);
    pen.triangle({197, 76}, {208, 75}, {201, 55}, {255, 150, 190, 255});
    drawHorn(pen, style.ballOnHorn ? 116 : 62, style.ballOnHorn);
    for (int i = 5; i >= 0; i--) {
        float k = (float)i;
        float x = 200 - k * 8.5f, y = 72 + k * 13;  // root, along the back of the neck
        pen.stroke({{x, y}, {x - 22, y - 5}, {x - 36, y + 15}, {x - 32, y + 34}, {x - 50, y + 46}},
                   7.5f, 2, RAINBOW[i]);
    }
    pen.stroke({{203, 70}, {216, 80}, {214, 96}, {222, 104}}, 6, 1.5f, RAINBOW[5]);
    pen.stroke({{201, 71}, {209, 84}, {206, 100}, {212, 112}}, 6, 1.5f, RAINBOW[0]);

    // Face.
    const Color ink{30, 15, 60, 255};
    pen.circle({230, 114}, 6.5f, ink);
    pen.circle({232, 111.5f}, 2.3f, WHITE);
    pen.line({226, 109}, {219, 106}, 2, ink);
    pen.line({225, 113}, {218, 113}, 2, ink);
    pen.circle({228, 132}, 6, {255, 130, 170, 255});
    pen.circle({255, 134}, 2, ink);
    pen.stroke({{256, 144}, {249, 145}, {243, 140}}, 1.2f, 1.2f, ink);
}

void drawOwl(Vector2 center, float scale, const OwlStyle& style, Color background) {
    // Clockwise, starting at the dip between the ear tufts.
    static const Points outline = smooth({
        {150, 48}, {190, 42}, {232, 14}, {234, 62}, {244, 110}, {250, 165}, {234, 222}, {195, 256},
        {150, 264}, {105, 256}, {66, 222}, {50, 165}, {56, 110}, {66, 62}, {68, 14}, {110, 42}}, true, 6);
    static const Points shape = triangulate(outline);
    static const Points wing = triangulate(smooth({
        {60, 128}, {82, 150}, {90, 190}, {74, 228}, {48, 250}, {34, 205}, {42, 160}}, true, 6));

    const Pen pen{center, scale, false, background};
    const Color shade = mix(style.body, {30, 20, 70, 255}, 0.35f);
    const Color ink{25, 15, 50, 255}, gold{255, 180, 50, 255};
    auto sides = [](Vector2 p, int side) { return side ? Vector2{300 - p.x, p.y} : p; };

    // Branch, with a leaf at each end.
    pen.stroke({{20, 272}, {100, 266}, {200, 272}, {282, 264}}, 8, 6, {150, 95, 55, 255});
    pen.stroke({{278, 262}, {290, 250}, {296, 238}}, 9, 2, {80, 200, 100, 255});
    pen.stroke({{24, 270}, {12, 258}, {4, 248}}, 9, 2, {80, 200, 100, 255});

    pen.triangles(shape, style.body);
    for (size_t i = 0; i < outline.size(); i++)
        pen.line(outline[i], outline[(i + 1) % outline.size()], 5, shade);

    // Belly with rows of feathers.
    for (int i = 0; i <= 10; i++) pen.circle({150, 178 + i * 3.0f}, 54, style.belly);
    for (int row = 0; row < 4; row++) {
        int n = row % 2 ? 2 : 3;
        for (int i = 0; i < n; i++) {
            float x = 150 + (i - (n - 1) / 2.0f) * 30, y = 168 + row * 20;
            pen.line({x - 9, y}, {x, y + 9}, 5, style.body);
            pen.line({x, y + 9}, {x + 9, y}, 5, style.body);
        }
    }

    for (int side = 0; side < 2; side++) {
        for (size_t i = 0; i + 2 < wing.size(); i += 3)
            pen.triangle(sides(wing[i], side), sides(wing[i + 1], side), sides(wing[i + 2], side), shade);
        for (float dx : {-14.f, 0.f, 14.f})  // toes
            pen.stroke({sides({118 + dx * 0.5f, 254}, side), sides({118 + dx, 276}, side)}, 6, 5, gold);

        Vector2 eye = sides({106, 104}, side);
        pen.circle(eye, 45, style.belly);
        if (style.wink && side) {
            pen.stroke({{eye.x - 24, eye.y - 2}, {eye.x, eye.y + 12}, {eye.x + 24, eye.y - 2}}, 4, 4, ink);
            continue;
        }
        pen.circle(eye, 34, style.eyes);
        pen.circle(eye, 20, ink);
        pen.circle({eye.x + 7, eye.y - 8}, 7, WHITE);
        pen.circle({eye.x - 7, eye.y + 8}, 3.5f, WHITE);
    }
    pen.triangle({134, 122}, {166, 122}, {150, 156}, gold);
    pen.triangle({150, 122}, {166, 122}, {150, 156}, {225, 130, 30, 255});
}

void drawFrog(Vector2 mouth, float scale, const FrogStyle& style, FrogMood mood) {
    const Pen pen{mouth, scale, false, BLACK, 0};
    const Color shade = mix(style.body, {10, 40, 40, 255}, 0.4f);
    const Color ink{15, 25, 30, 255};
    auto sides = [](Vector2 p, int side) { return side ? Vector2{300 - p.x, p.y} : p; };
    const bool full = mood == FrogMood::Full, open = mood == FrogMood::Open;
    const bool shut = full || mood == FrogMood::Asleep;

    for (int side = 0; side < 2; side++) {
        pen.ellipse(sides({52, 232}, side), 44, 36, shade);  // folded hind legs
        for (float dx : {-24.f, -8.f, 8.f})
            pen.stroke({sides({52, 262}, side), sides({40 + dx, 280}, side)}, 7, 9, style.body);
    }
    // Body, fatter after a meal, and head.
    pen.ellipse({150, 212}, full ? 104.0f : 86.0f, 66, shade);
    pen.ellipse({150, 210}, full ? 100.0f : 82.0f, 63, style.body);
    pen.ellipse({150, 218}, full ? 80.0f : 58.0f, 50, style.belly);
    for (int side = 0; side < 2; side++) {
        pen.stroke({sides({88, 210}, side), sides({84, 245}, side), sides({92, 268}, side)}, 14, 11, style.body);
        for (float dx : {-16.f, 0.f, 16.f})
            pen.stroke({sides({92, 266}, side), sides({92 + dx, 282}, side)}, 7, 8, style.body);
        pen.circle(sides({88, 82}, side), 39, shade);
    }
    pen.ellipse({150, 140}, 114, 69, shade);
    pen.ellipse({150, 138}, 110, 66, style.body);

    for (int side = 0; side < 2; side++) {
        Vector2 eye = sides({88, 80}, side);
        pen.circle(eye, 35, style.body);
        if (shut) {
            pen.stroke({{eye.x - 20, eye.y}, {eye.x, eye.y + 11}, {eye.x + 20, eye.y}}, 4, 4, ink);
        } else {
            pen.circle(eye, 26, {255, 240, 150, 255});
            pen.ellipse(eye, 19, 10, ink);
            pen.circle({eye.x + 7, eye.y - 5}, 5, WHITE);
        }
        pen.circle(sides({136, 112}, side), 4, ink);
        pen.circle(sides({64, 146}, side), 13, mix(style.body, {255, 110, 120, 255}, 0.5f));
    }
    if (style.warts)
        for (Vector2 w : {Vector2{126, 88}, {150, 98}, {174, 86}, {52, 122}, {246, 118}, {76, 196}, {226, 200}, {60, 226}, {242, 232}})
            pen.circle(w, 7, shade);

    if (open) {
        pen.ellipse({150, 158}, 62, 36, ink);
        pen.ellipse({150, 172}, 42, 18, {210, 60, 90, 255});
    } else {
        pen.stroke({{80, 146}, {112, 164}, {150, 169}, {188, 164}, {220, 146}}, 4, 4, ink);
    }
}

void drawSnore(Vector2 mouth, float time) {
    constexpr int COUNT = 3;
    for (int i = 0; i < COUNT; i++) {
        float k = time / 3 + (float)i / COUNT;
        k -= std::floor(k);  // 0: at the frog, 1: gone
        float r = 3 + 5 * k, w = 1.5f + k;
        float x = mouth.x + 26 + 16 * k + 3 * std::sin(k * 9), y = mouth.y - 20 - 40 * k;
        Color c = Fade({190, 215, 255, 255}, std::min(1.0f, 3 * (1 - k)));
        DrawLineEx({x - r, y - r}, {x + r, y - r}, w, c);
        DrawLineEx({x + r, y - r}, {x - r, y + r}, w, c);
        DrawLineEx({x - r, y + r}, {x + r, y + r}, w, c);
    }
}

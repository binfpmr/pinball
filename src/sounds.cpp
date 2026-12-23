#include "sounds.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {
constexpr int RATE = 44100;

// gen(t) returns a sample in -1..1 for time t in seconds.
template <class F>
Sound make(float seconds, F gen) {
    std::vector<int16_t> data((size_t)(seconds * RATE));
    for (size_t i = 0; i < data.size(); i++) {
        float t = (float)i / RATE;
        float fade = std::min(1.0f, (seconds - t) / 0.01f);  // no click at the end
        data[i] = (int16_t)(std::clamp(gen(t) * fade, -1.0f, 1.0f) * 32000);
    }
    return LoadSoundFromWave({(unsigned)data.size(), RATE, 16, 1, data.data()});
}

float sine(float phase) { return std::sin(2 * PI * phase); }
float square(float phase) { return phase - std::floor(phase) < 0.5f ? 1.0f : -1.0f; }
float noise() { return GetRandomValue(-1000, 1000) / 1000.0f; }
float decay(float t, float rate) { return std::exp(-t * rate); }
// Phase of a tone sliding linearly from f0 to f1 over d seconds.
float slide(float t, float f0, float f1, float d) { return f0 * t + (f1 - f0) * t * t / (2 * d); }
// Phase and envelope of a sequence of equal notes.
float notes(float t, const std::vector<float>& f, float len) {
    size_t i = std::min((size_t)(t / len), f.size() - 1);
    return square(f[i] * t) * decay(t - i * len, 8);
}
}

Sounds::Sounds() {
    InitAudioDevice();
    ready = IsAudioDeviceReady();
    if (!ready) return;
    auto set = [&](Sfx s, Sound snd) { sounds[(int)s] = snd; };
    set(Sfx::Flipper, make(0.07f, [](float t) {
        return 0.5f * sine(110 * t) * decay(t, 40) + 0.25f * noise() * decay(t, 150); }));
    set(Sfx::Wall, make(0.05f, [](float t) {
        return 0.5f * sine(420 * t) * decay(t, 90); }));
    set(Sfx::Bumper, make(0.18f, [](float t) {
        return 0.3f * square(slide(t, 750, 300, 0.18f)) * decay(t, 18); }));
    set(Sfx::Sling, make(0.12f, [](float t) {
        return 0.3f * square(slide(t, 300, 700, 0.12f)) * decay(t, 20); }));
    set(Sfx::Target, make(0.4f, [](float t) {
        return (0.35f * sine(1320 * t) + 0.15f * sine(3300 * t)) * decay(t, 10); }));
    set(Sfx::Bonus, make(0.75f, [](float t) {
        return 0.3f * notes(t, {523, 659, 784, 1047, 1319, 1568}, 0.1f); }));
    set(Sfx::Launch, make(0.35f, [](float t) {
        return 0.4f * sine(slide(t, 150, 900, 0.35f)) * decay(t, 6) + 0.3f * noise() * decay(t, 60); }));
    set(Sfx::Hole, make(0.7f, [](float t) {
        return 0.4f * sine(slide(t, 900, 150, 0.7f) + 0.8f * sine(9 * t)) * decay(t, 3); }));
    set(Sfx::Eject, make(0.25f, [](float t) {
        return 0.5f * sine(slide(t, 200, 1000, 0.25f)) * decay(t, 12) + 0.3f * noise() * decay(t, 80); }));
    set(Sfx::Rail, make(0.5f, [](float t) {
        return 0.15f * noise() * decay(t, 6) + 0.2f * sine(slide(t, 300, 600, 0.5f)) * decay(t, 5); }));
    set(Sfx::Tongue, make(0.22f, [](float t) {
        return 0.45f * sine(slide(t, 250, 1600, 0.22f)) * decay(t, 7); }));
    set(Sfx::Croak, make(0.55f, [](float t) {
        // Two pulses of a low buzz chopped at 28 Hz.
        float u = t < 0.22f ? t : t - 0.22f;
        float chop = 0.5f + 0.5f * sine(28 * t);
        return 0.45f * square(slide(u, 170, 105, 0.33f)) * chop * decay(u, 7); }));
    set(Sfx::RailDone, make(0.4f, [](float t) {
        return 0.25f * notes(t, {784, 1047, 1319}, 0.08f); }));
}

Sounds::~Sounds() {
    if (ready)
        for (auto& s : sounds) UnloadSound(s);
    CloseAudioDevice();
}

void Sounds::play(const Event& e) {
    if (!ready) return;
    Sound s = sounds[(int)e.sfx];
    SetSoundVolume(s, 0.2f + 0.8f * e.strength);
    SetSoundPitch(s, 1 + GetRandomValue(-40, 40) / 1000.0f);
    PlaySound(s);
}

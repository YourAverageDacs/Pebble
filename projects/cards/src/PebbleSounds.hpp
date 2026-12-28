#pragma once
// Pebble's own sounds, made here (no files needed). A .wav of the same name in
// sdmc:/switch/CardsNX/sounds/pebble replaces one.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace cards {
namespace pebblesfx {

constexpr int kRate = 32000;
constexpr float kTau = 6.28318531f;

struct Mix {
    std::vector<float> s;
    explicit Mix(float seconds) : s(static_cast<size_t>(seconds * kRate), 0.f) {}
    // A glassy note from `at`, sliding from f0 to f1 Hz, dying away in `decay` seconds.
    void tone(float at, float f0, float f1, float decay, float gain) {
        float phase = 0.f;
        for (size_t i = static_cast<size_t>(at * kRate); i < s.size(); ++i) {
            const float t = static_cast<float>(i) / kRate - at;
            phase += kTau * (f1 + (f0 - f1) * std::exp(-t * 28.f)) / kRate;
            const float env = std::min(1.f, t / 0.004f) * std::exp(-t / decay);
            s[i] += gain * env * (std::sin(phase) + 0.28f * std::sin(2.f * phase) * std::exp(-t / (decay * 0.5f)));
        }
    }
    // Air: noise through a band that moves from f0 to f1 Hz, swelling and fading.
    void air(float at, float length, float f0, float f1, float gain) {
        std::uint32_t seed = 0x2545F491u;
        float low = 0.f, band = 0.f;
        const size_t from = static_cast<size_t>(at * kRate), n = static_cast<size_t>(length * kRate);
        for (size_t i = 0; i < n && from + i < s.size(); ++i) {
            const float u = static_cast<float>(i) / n;
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            const float white = static_cast<float>(seed & 0xFFFF) / 32768.f - 1.f;
            const float f = 2.f * std::sin(3.14159265f * (f0 + (f1 - f0) * u) / kRate);
            low += f * band;
            band += f * (white - low - 0.7f * band);
            const float env = std::sin(3.14159265f * u);
            s[from + i] += gain * env * env * band;
        }
    }
    std::vector<unsigned char> wav() const {
        const std::uint32_t bytes = static_cast<std::uint32_t>(s.size() * 2);
        std::vector<unsigned char> out(44 + bytes);
        auto text = [&](size_t at, const char* t) { std::memcpy(&out[at], t, 4); };
        auto le = [&](size_t at, std::uint32_t v, int n) {
            for (int i = 0; i < n; ++i) out[at + i] = static_cast<unsigned char>(v >> (8 * i));
        };
        text(0, "RIFF"), le(4, 36 + bytes, 4), text(8, "WAVE"), text(12, "fmt "), le(16, 16, 4), le(20, 1, 2),
        le(22, 1, 2), le(24, kRate, 4), le(28, kRate * 2, 4), le(32, 2, 2), le(34, 16, 2), text(36, "data"), le(40, bytes, 4);
        for (size_t i = 0; i < s.size(); ++i) {
            const float tail = std::min(1.f, static_cast<float>(s.size() - i) / (0.008f * kRate)); // no click at the end
            const int v = static_cast<int>(std::clamp(s[i] * tail, -1.f, 1.f) * 32767.f);
            le(44 + i * 2, static_cast<std::uint32_t>(v), 2);
        }
        return out;
    }
};

inline const char* const kNames[] = {"navigation", "activation", "confirm",    "launch_game", "show_modal", "hide_modal",
                                     "tab_transition", "toggle_on", "toggle_off", "peel",    "unlock"};

inline std::vector<unsigned char> make(const std::string& name) {
    if (name == "navigation") { Mix m(0.11f); m.tone(0, 1500, 1870, 0.022f, 0.3f); m.tone(0, 2800, 2800, 0.012f, 0.1f); return m.wav(); }
    if (name == "activation") { Mix m(0.3f); m.tone(0, 520, 1175, 0.07f, 0.34f); m.tone(0.035f, 1760, 1760, 0.06f, 0.14f); return m.wav(); }
    if (name == "confirm") { Mix m(0.45f); m.tone(0, 988, 988, 0.09f, 0.28f); m.tone(0.08f, 1480, 1480, 0.12f, 0.28f); return m.wav(); }
    if (name == "launch_game") {
        Mix m(1.1f);
        m.air(0, 0.6f, 500, 3600, 0.12f);
        const float notes[] = {659.3f, 987.8f, 1318.5f, 1975.5f};
        for (int i = 0; i < 4; ++i) m.tone(0.07f * i, notes[i], notes[i], 0.28f, 0.18f);
        return m.wav();
    }
    if (name == "show_modal") { Mix m(0.25f); m.tone(0, 420, 840, 0.06f, 0.26f); m.air(0, 0.18f, 900, 2600, 0.07f); return m.wav(); }
    if (name == "hide_modal") { Mix m(0.22f); m.tone(0, 900, 460, 0.05f, 0.24f); m.air(0, 0.16f, 2400, 700, 0.07f); return m.wav(); }
    if (name == "tab_transition") { Mix m(0.26f); m.air(0, 0.24f, 700, 3000, 0.16f); m.tone(0.02f, 700, 1050, 0.05f, 0.1f); return m.wav(); }
    if (name == "toggle_on") { Mix m(0.16f); m.tone(0, 900, 1500, 0.035f, 0.26f); return m.wav(); }
    if (name == "toggle_off") { Mix m(0.16f); m.tone(0, 1200, 720, 0.035f, 0.26f); return m.wav(); }
    if (name == "peel") { Mix m(0.34f); m.air(0, 0.32f, 1400, 5200, 0.2f); m.air(0.05f, 0.2f, 3000, 2000, 0.08f); return m.wav(); }
    Mix m(1.0f); // unlock
    m.air(0, 0.5f, 600, 4200, 0.1f);
    m.tone(0.02f, 587.3f, 587.3f, 0.3f, 0.18f);
    m.tone(0.1f, 880, 880, 0.3f, 0.18f);
    m.tone(0.18f, 1480, 1480, 0.34f, 0.16f);
    return m.wav();
}

} // namespace pebblesfx
} // namespace cards

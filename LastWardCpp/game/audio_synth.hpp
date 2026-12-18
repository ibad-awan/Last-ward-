// audio_synth.hpp - procedural sound effects, a direct port of the Python gen_* functions (same maths, same envelopes).
// No audio device needed: every function returns mono float samples in [-1, 1] at 22050 Hz.
// (The Python version used random.Random(seed); here a small xorshift generator gives the same kind of noise.)
#pragma once
#include <cmath>
#include <cstdint>
#include "../dsa/dynarray.hpp"
#include "core.hpp"

namespace synth {
using dsa::DynArray;
constexpr int SR = 22050;
using Samples = DynArray<float>;

struct Noise {                                   // uniform noise in [-1, 1)
    std::uint32_t s;
    explicit Noise(std::uint32_t seed) : s(seed * 2654435761u + 12345u) {}
    double next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s / 2147483648.0) - 1.0; }
};
inline double clampf(double v, double a, double b) { return v < a ? a : (v > b ? b : v); }
inline double two_pi() { return 2.0 * kPI; }

// multi-tap hospital-hallway echo followed by a gentle low-pass on the tail
inline Samples addReverb(const Samples& in, double wet = 0.35) {
    std::size_t n = in.size();
    const double delaysS[5] = {0.041, 0.079, 0.131, 0.197, 0.271}, gains[5] = {0.40, 0.29, 0.20, 0.14, 0.08};
    std::size_t delays[5], maxd = 0;
    for (int i = 0; i < 5; ++i) { delays[i] = static_cast<std::size_t>(SR * delaysS[i]); maxd = std::max(maxd, delays[i]); }
    std::size_t total = n + maxd + static_cast<std::size_t>(SR * 0.15);
    Samples out(total, 0.0f);
    for (std::size_t i = 0; i < n; ++i) out[i] = in[i];
    for (int t = 0; t < 5; ++t) for (std::size_t i = 0; i < n; ++i) out[i + delays[t]] += static_cast<float>(in[i] * gains[t] * wet);
    double lp = 0;
    for (std::size_t i = n; i < total; ++i) { lp = lp * 0.65 + out[i] * 0.35; out[i] = static_cast<float>(lp); }
    return out;
}

inline Samples growl() {                         // deep, guttural creature snarl
    std::size_t n = static_cast<std::size_t>(SR * 2.0); Samples out; Noise rng(42);
    double ph1 = 0, ph2 = 0, ph3 = 0, lp = 0;
    for (std::size_t i = 0; i < n; ++i) {
        double t = double(i) / SR;
        double env = std::min(1.0, t / 0.18) * std::max(0.0, 1.0 - std::pow(t / 2.0, 1.3));
        double baseF = 42.0 - 10.0 * (t / 2.0) + 4.5 * std::sin(two_pi() * 5.2 * t);
        double rasp = 0.65 + 0.35 * std::sin(two_pi() * 29.0 * t + 1.5 * std::sin(two_pi() * 6.0 * t));
        ph1 += two_pi() * baseF / SR; ph2 += two_pi() * (baseF * 1.498) / SR; ph3 += two_pi() * (baseF * 2.01) / SR;
        lp = lp * 0.86 + rng.next() * 0.14;
        double throat = std::tanh(2.8 * (std::sin(ph1) + 0.65 * std::sin(ph2) + 0.4 * std::sin(ph3)));
        double x = (throat * rasp * 0.78 + lp * 1.5) * env;
        out.push_back(static_cast<float>(std::tanh(1.6 * x) * 0.88));
    }
    return addReverb(out, 0.45);
}

inline Samples drip(Rng& rng) {
    std::size_t n = static_cast<std::size_t>(SR * 0.35); Samples out; double ph = 0, f0 = rng.uniform(680, 920);
    for (std::size_t i = 0; i < n; ++i) {
        double t = double(i) / SR, f = f0 + 1350 * (1 - std::exp(-t * 48));
        ph += two_pi() * f / SR;
        out.push_back(static_cast<float>(std::sin(ph) * std::exp(-t * 28) * std::min(1.0, t * 400) * 0.50));
    }
    return addReverb(out, 0.55);
}

inline Samples heartbeat() {
    std::size_t n = static_cast<std::size_t>(SR * 0.9); Samples out(n, 0.0f); double lp = 0;
    const double beats[2][3] = {{0.0, 1.0, 44.0}, {0.27, 0.72, 38.0}};
    for (auto& b : beats) {
        std::size_t s0 = static_cast<std::size_t>(b[0] * SR); double ph = 0;
        for (std::size_t i = 0; i < static_cast<std::size_t>(0.35 * SR); ++i) {
            if (s0 + i >= n) break;
            double t = double(i) / SR, f = b[2] * std::exp(-t * 4.5) + 18.0;
            ph += two_pi() * f / SR;
            double raw = std::sin(ph) + 0.35 * std::sin(ph * 2.0);
            lp = lp * 0.78 + raw * 0.22;
            out[s0 + i] += static_cast<float>(lp * std::exp(-t * 14.0) * b[1]);
        }
    }
    for (std::size_t i = 0; i < n; ++i) out[i] = static_cast<float>(clampf(out[i] * 1.35, -1, 1));
    return out;
}

inline Samples stinger() {                       // piercing jump-scare scream + sub-bass impact
    std::size_t n = static_cast<std::size_t>(SR * 1.85); Samples out; Noise rng(13);
    double ph1 = 0, ph2 = 0, ph3 = 0, subPh = 0, bp = 0;
    for (std::size_t i = 0; i < n; ++i) {
        double t = double(i) / SR;
        double env = std::min(1.0, t / 0.012) * std::exp(-t * 1.45);
        double subF = 26.0 + 84.0 * std::exp(-t * 16.0);
        subPh += two_pi() * subF / SR;
        double slam = std::sin(subPh) * std::exp(-t * 4.5) * 0.95;
        double jitter = 1.0 + 0.09 * std::sin(two_pi() * 43.0 * t) + 0.04 * rng.next();
        double fScream = (1480.0 - 380.0 * t + 190.0 * std::sin(two_pi() * 8.5 * t)) * jitter;
        ph1 += two_pi() * fScream / SR; ph2 += two_pi() * (fScream * 1.414) / SR; ph3 += two_pi() * (fScream * 1.98) / SR;
        double vocal = std::tanh(3.6 * (std::sin(ph1) + 0.7 * std::sin(ph2) + 0.45 * std::sin(ph3)));
        bp = bp * 0.55 + rng.next() * 0.45;
        double shriek = (vocal * 0.85 + bp * 0.65) * env;
        out.push_back(static_cast<float>(clampf(std::tanh(1.7 * (slam + shriek)), -1, 1) * 0.95));
    }
    return addReverb(out, 0.45);
}

inline Samples thud() {                          // heavy weight shift, claw scrape, wet squelch
    std::size_t n = static_cast<std::size_t>(SR * 0.48); Samples out; Noise rng(29);
    double lp1 = 0, lp2 = 0, scrapePh = 0;
    for (std::size_t i = 0; i < n; ++i) {
        double t = double(i) / SR, noise = rng.next();
        lp1 = lp1 * 0.93 + noise * 0.07; lp2 = lp2 * 0.90 + lp1 * 0.10;
        double weight = lp2 * 6.5 * (std::min(1.0, t / 0.015) * std::exp(-t * 14.0));
        double scrapeEnv = std::pow(std::max(0.0, std::sin(kPI * clampf((t - 0.06) / 0.34, 0, 1))), 1.6);
        scrapePh += two_pi() * (420.0 + 260.0 * std::sin(two_pi() * 19.0 * t) + 120.0 * noise) / SR;
        double claw = std::tanh(2.4 * std::sin(scrapePh)) * scrapeEnv * 0.16;
        double wetEnv = std::exp(-std::pow((t - 0.04) / 0.05, 2.0));
        double wet = (noise - lp1) * wetEnv * 0.35;
        out.push_back(static_cast<float>(clampf(std::tanh(1.6 * (weight + claw + wet)), -1, 1) * 0.9));
    }
    return addReverb(out, 0.32);
}

inline Samples step(int seed) {
    std::size_t n = static_cast<std::size_t>(SR * 0.11); Samples out; Noise rng(seed);
    double bp1 = 0, bp2 = 0, pitch = 0.82 + (seed % 3) * 0.06;
    for (std::size_t i = 0; i < n; ++i) {
        double t = double(i) / SR; bp1 = bp1 * pitch + rng.next() * (1.0 - pitch); bp2 = bp2 * 0.72 + bp1 * 0.28;
        out.push_back(static_cast<float>(bp2 * std::min(1.0, t / 0.004) * std::exp(-t * 42.0) * 2.1));
    }
    return addReverb(out, 0.20);
}

inline Samples chime() {                         // key jingle + cold music-box motif
    std::size_t n = static_cast<std::size_t>(SR * 1.3); Samples out; Noise rng(99);
    const double notes[4][2] = {{0.05, 587.33}, {0.14, 698.46}, {0.23, 880.0}, {0.32, 1046.5}};
    for (std::size_t i = 0; i < n; ++i) {
        double t = double(i) / SR, clink = 0, bell = 0;
        if (t < 0.18) clink = (std::sin(two_pi() * 3420 * t) + 0.7 * std::sin(two_pi() * 5180 * t) + 0.4 * rng.next()) * std::exp(-t * 38.0) * 0.35;
        for (auto& nt : notes) if (t >= nt[0]) { double tt = t - nt[0]; bell += (std::sin(two_pi() * nt[1] * tt) + 0.25 * std::sin(two_pi() * nt[1] * 2.0 * tt)) * std::min(1.0, tt / 0.005) * std::exp(-tt * 3.2) * 0.22; }
        out.push_back(static_cast<float>(clampf(clink + bell, -1, 1)));
    }
    return addReverb(out, 0.45);
}

inline Samples creak() {                         // rusty closet hinge
    std::size_t n = static_cast<std::size_t>(SR * 0.65); Samples out; Noise rng(31); double ph = 0;
    for (std::size_t i = 0; i < n; ++i) {
        double t = double(i) / SR;
        double slip = std::sin(two_pi() * 14.0 * t + 2.2 * std::sin(two_pi() * 4.5 * t));
        ph += two_pi() * (165.0 + 85.0 * slip - 55.0 * t) / SR;
        double env = std::min(1.0, t / 0.06) * std::pow(std::max(0.0, 1.0 - t / 0.65), 0.8);
        double friction = std::tanh(3.5 * std::sin(ph)) * (0.6 + 0.4 * std::sin(two_pi() * 38 * t));
        out.push_back(static_cast<float>((friction + rng.next() * 0.10) * env * 0.45));
    }
    return addReverb(out, 0.40);
}

inline Samples win() {                           // warm resolving chord
    std::size_t n = static_cast<std::size_t>(SR * 2.4); Samples out;
    const double notes[5][2] = {{0.0, 261.63}, {0.18, 329.63}, {0.36, 392.00}, {0.54, 493.88}, {0.75, 523.25}};
    for (std::size_t i = 0; i < n; ++i) {
        double t = double(i) / SR, v = 0;
        for (auto& nt : notes) if (t >= nt[0]) { double tt = t - nt[0]; v += (std::sin(two_pi() * nt[1] * tt) + 0.3 * std::sin(two_pi() * nt[1] * 2 * tt)) * std::min(1.0, tt / 0.08) * std::exp(-tt * 1.6) * 0.2; }
        out.push_back(static_cast<float>(v));
    }
    return addReverb(out, 0.5);
}

// Seamless 8-second suspense loop. Only used when menu_music.mp3 / game_music.mp3 are not found next to the game.
inline Samples drone() {
    double dur = 8.0; std::size_t n = static_cast<std::size_t>(SR * dur); Samples out;
    const double fRoot = 36.75, fB2 = 39.0, fFifth = 55.125, fStr1 = 293.625, fStr2 = 311.125, fHigh = 622.25;
    for (std::size_t i = 0; i < n; ++i) {
        double t = double(i) / SR, beat = std::fmod(t, 2.0) / 2.0, pulse = 0.45 + 0.55 * std::pow(std::sin(kPI * beat), 2);
        double bassF = (t >= 6.0 && t < 7.6) ? fB2 : fRoot;
        double bass = (0.65 * std::sin(two_pi() * bassF * t) + 0.30 * std::tanh(1.8 * std::sin(two_pi() * bassF * 2.0 * t)) + 0.20 * std::sin(two_pi() * fFifth * t)) * pulse;
        double swell = std::pow(std::sin(kPI * (t / dur)), 1.5), vib = 1.0 + 0.004 * std::sin(two_pi() * 4.5 * t);
        double strings = (std::tanh(2.0 * std::sin(two_pi() * fStr1 * vib * t)) + 0.85 * std::tanh(2.0 * std::sin(two_pi() * fStr2 * vib * t)) + 0.25 * std::sin(two_pi() * fHigh * t)) * swell * 0.16;
        out.push_back(static_cast<float>(clampf(std::tanh(1.25 * (bass * 0.48 + strings)), -1, 1)));
    }
    return out;
}

// Interleaved 16-bit stereo; `spread` seconds of delay on the right channel widens the sound a little.
inline DynArray<std::int16_t> toStereo16(const Samples& s, double spread) {
    DynArray<std::int16_t> buf; std::size_t delay = static_cast<std::size_t>(SR * spread);
    for (std::size_t i = 0; i < s.size(); ++i) {
        double l = s[i], r = (delay && i >= delay) ? s[i - delay] : (delay ? s[0] : s[i]);
        buf.push_back(static_cast<std::int16_t>(clampf(l, -1, 1) * 30500));
        buf.push_back(static_cast<std::int16_t>(clampf(r, -1, 1) * 30500));
    }
    return buf;
}
}  // namespace synth

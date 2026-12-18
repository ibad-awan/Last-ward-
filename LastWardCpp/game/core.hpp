// core.hpp - constants, small math types, random numbers (same values as the Python version)
#pragma once
#include <algorithm>
#include <cmath>
#include <random>
#include <string>

constexpr int SCREEN_W = 1024, SCREEN_H = 640;
constexpr int TILE = 40;                       // 1 "meter" = 1 tile = 40 px
constexpr double CHASE_DIST = 10 * TILE;       // the monster notices you inside 10 meters
constexpr double LOSE_DIST = 16 * TILE;        // ...and loses you beyond this (for 3 s)
constexpr double PLAYER_SPEED = 150, PLAYER_R = 11;
constexpr double MONSTER_PATROL_SPEED = 62, MONSTER_CHASE_BASE = 122, MONSTER_MAX_SPEED = 165;
constexpr double LIGHT_RANGE = 330;
constexpr int TOTAL_KEYS = 4;
constexpr double ROUTE_EXPLORE = 0.2;          // chance the monster ignores what it learned and wanders randomly
constexpr double PLAYER_STRIDE = 14.0, MONSTER_STRIDE = 13.0;   // pixels walked per animation frame
constexpr double kPI = 3.14159265358979323846;

struct Vec2 { double x = 0, y = 0; };
struct IVec {
    int x = -1, y = -1;
    bool operator==(const IVec& o) const { return x == o.x && y == o.y; }
    bool operator!=(const IVec& o) const { return !(*this == o); }
    bool valid() const { return x >= 0; }
};

inline double clampd(double v, double a, double b) { return std::max(a, std::min(b, v)); }
inline double lerpd(double a, double b, double t) { return a + (b - a) * t; }
inline double angleLerp(double a, double b, double t) {
    double d = std::fmod(b - a + kPI, 2 * kPI); if (d < 0) d += 2 * kPI; d -= kPI;
    return a + d * t;
}

struct Rng {
    std::mt19937 g;
    explicit Rng(unsigned seed = std::random_device{}()) : g(seed) {}
    double uniform(double a, double b) { return std::uniform_real_distribution<double>(a, b)(g); }
    double rand01() { return uniform(0.0, 1.0); }
    int randint(int a, int b) { return std::uniform_int_distribution<int>(a, b)(g); }   // inclusive
};

enum class Face { Right = 0, Down = 1, Left = 2, Up = 3 };
inline const char* faceName(Face f) { static const char* n[] = {"right", "down", "left", "up"}; return n[static_cast<int>(f)]; }

// Which of the 4 sprite directions an angle (radians, y down) is. `prev` makes the choice slightly sticky so a
// wobbling angle does not flicker between sprites.
inline Face facingOf(double angle, const Face* prev = nullptr) {
    double deg = std::fmod(angle * 180.0 / kPI, 360.0); if (deg < 0) deg += 360.0;
    Face best = Face::Right; double bd = 999.0;
    const double centres[4] = {0, 90, 180, 270};
    for (int i = 0; i < 4; ++i) {
        double d = std::fabs(std::fmod(deg - centres[i] + 180.0 + 720.0, 360.0) - 180.0) - ((prev && static_cast<int>(*prev) == i) ? 24.0 : 0.0);
        if (d < bd) { best = static_cast<Face>(i); bd = d; }
    }
    return best;
}

// Sound requests are passed from the game logic to the audio layer through a queue (see game.hpp).
enum SoundId { SND_STEP, SND_GROWL, SND_DRIP, SND_HEART, SND_STINGER, SND_THUD, SND_CHIME, SND_CREAK, SND_WIN };
struct SoundEvent { int id = 0; double vol = 1.0, x = 0, y = 0, maxd = 0; bool positional = false; };

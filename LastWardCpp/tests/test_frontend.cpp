// Drives the real front end (main.cpp) against the raylib stub for thousands of frames with scripted input.
#include <cstdio>
#include <cmath>
#include <set>
#include <string>
#include "raylib.h"
namespace stub { extern long frame, maxFrames; extern std::set<std::string> texts; extern long drawCalls, soundsPlayed, tris; extern int maxBlendDepth; extern bool cursorHidden;
  extern bool (*pressed)(int, long); extern bool (*down)(int, long); extern Vector2 (*mouse)(long); }
int run(int, char**);

static bool pressedFn(int k, long f) {
    if (k == KEY_ENTER) return f == 5 || f == 4001 || f == 7001;            // start a run (again after ESC)
    if (k == KEY_H) return f % 97 == 0;
    if (k == KEY_F3) return f == 300 || f == 900; if (k == KEY_F5) return f == 400 || f == 800; if (k == KEY_F4) return f == 600;
    if (k == KEY_R) return f % 500 == 0;
    if (k == KEY_ESCAPE) return f == 4000 || f == 7000;                     // back to the title, then (later) ESC on the title would quit
    return false;
}
static bool downFn(int k, long f) {
    int phase = (int)((f / 70) % 8);
    if (k == KEY_D) return phase == 0 || phase == 1 || phase == 7; if (k == KEY_S) return phase == 2 || phase == 3; if (k == KEY_A) return phase == 4 || phase == 5; if (k == KEY_W) return phase == 6 || phase == 7;
    return false;
}
static Vector2 mouseFn(long f) { return Vector2{(float)(512 + 400 * std::cos(f * 0.03)), (float)(320 + 250 * std::sin(f * 0.021))}; }

int main(int argc, char** argv) {
    long frames = argc > 1 ? std::atol(argv[1]) : 9000;
    stub::maxFrames = frames; stub::pressed = pressedFn; stub::down = downFn; stub::mouse = mouseFn;
    int rc = run(0, nullptr);
    int bad = rc != 0;
    auto saw = [&](const char* needle) { bool f = false; for (const auto& s : stub::texts) if (s.find(needle) != std::string::npos) f = true; std::printf("  screen text %-34s %s\n", needle, f ? "seen" : "MISSING"); return f; };
    std::printf("frames %ld, draw calls %ld, triangles %ld, sounds played %ld, max blend nesting %d\n", stub::frame, stub::drawCalls, stub::tris, stub::soundsPlayed, stub::maxBlendDepth);
    bad += !saw("PLAY") + !saw("KEYS   ") + !saw("YOU DIED") + !saw("MONSTER BRAIN") + !saw("DATA STRUCTURES AT WORK") + !saw("Sorting 4000 random") + !saw("[H]  Hide in closet");
    bad += !(stub::soundsPlayed > 50) + !(stub::tris > 1000);
    std::printf(bad ? "FRONTEND TEST FAILED\n" : "FRONTEND TEST PASSED\n");
    return bad;
}

#include <cstdio>
#include "../game/audio_synth.hpp"
using namespace synth;
int main() {
    Rng rng(1); int bad = 0;
    struct Item { const char* name; Samples s; double minSec, maxSec; } items[] = {
        {"growl", growl(), 2.0, 3.5}, {"drip", drip(rng), 0.35, 1.2}, {"heart", heartbeat(), 0.85, 0.95}, {"stinger", stinger(), 1.85, 3.2}, {"thud", thud(), 0.48, 1.4},
        {"step", step(11), 0.11, 0.9}, {"chime", chime(), 1.3, 2.5}, {"creak", creak(), 0.65, 1.8}, {"win", win(), 2.4, 3.6}, {"drone", drone(), 8.0, 8.0}};
    for (auto& it : items) {
        double peak = 0, rms = 0; bool nan = false;
        for (float v : it.s) { if (std::isnan(v) || std::isinf(v)) nan = true; peak = std::max(peak, double(std::fabs(v))); rms += double(v) * v; }
        rms = std::sqrt(rms / it.s.size()); double sec = double(it.s.size()) / SR;
        bool ok = !nan && peak > 0.05 && peak <= 1.5 && rms > 0.005 && sec >= it.minSec - 1e-6 && sec <= it.maxSec;
        std::printf("%-8s %5.2fs  peak %.3f  rms %.3f  %s\n", it.name, sec, peak, rms, ok ? "ok" : "BAD"); bad += !ok;
    }
    auto st = toStereo16(items[3].s, 0.008); bad += st.size() != items[3].s.size() * 2;
    for (auto v : st) if (v > 30500 || v < -30500) ++bad;      // reverb can overshoot 1.0; conversion must clamp it
    // the drone loops: first and last samples should be close (click-free)
    const Samples& d = items[9].s; bad += std::fabs(d[0] - d[d.size() - 1]) > 0.05;
    std::printf(bad ? "AUDIO TESTS FAILED\n" : "AUDIO TESTS PASSED\n"); return bad;
}

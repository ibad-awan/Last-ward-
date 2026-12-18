// brain.hpp - what the monster LEARNS about you (online machine learning), saved with Huffman compression.
//
//   Route model     : variable-order Markov chain (order 1 and 2) over the 8 rooms, with decay so recent habits win
//   Hiding habits   : decayed counts per closet kept in a BINARY SEARCH TREE keyed by tile id
//   Adaptive skill  : the last 6 run scores in a circular-array DEQUE (sliding window)
//   Route history   : DOUBLY LINKED LIST (forward = what you did, backward = "the last 2 rooms you visited")
//   Leaderboard     : BST keyed by (score, run number); inorder = sorted, reverse inorder = best first
//   Saving          : text -> Huffman encoding -> file ; loading reverses it, so a corrupt file can never crash the game
#pragma once
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "../dsa/dsa.hpp"
#include "core.hpp"

using namespace dsa;

constexpr int NR = 8;                                   // rooms in the hospital

struct RunKey {
    double score; int seq;
    bool operator<(const RunKey& o) const { return score != o.score ? score < o.score : seq < o.seq; }
};
struct RunRecord { double seconds; bool escaped; };

class RouteBrain {
public:
    static constexpr double DECAY = 0.97;
    DoublyLinkedList<int> history;                      // rooms visited in the current run, in order
    int visits = 0, runs = 0;
    double start[NR] = {0};
    double t1[NR][NR] = {{0}};                          // t1[a][b]    : times you went a -> b
    double t2[NR][NR][NR] = {{{0}}};                    // t2[a][b][c] : times you went a -> b -> c (more specific)
    BST<int, double> hide;                              // closet tile id -> decayed number of times you hid there
    Deque<double> scores{6};                            // how well you did in recent runs (0 = died at once, 1 = escaped)
    BST<RunKey, RunRecord> board;                       // every finished run
    int runSeq = 0;
    std::string path;
    double lastRatio = 0;                               // compressed size / original size of the last save (for the F5 panel)
    std::size_t lastRawBytes = 0, lastPackedBytes = 0;

    explicit RouteBrain(std::string savePath, Rng* rng) : path(std::move(savePath)), rng_(rng) { load(); }

    // ---------------- learning ----------------
    void newRun() { history.clear(); ++runs; }

    void record(int room) {
        if (!history.isEmpty() && history.back()->data == room) return;
        if (history.isEmpty()) bump(start, room);
        else {
            int a = history.back()->data;
            bump(t1[a], room);
            if (history.length() >= 2) bump(t2[history.back()->prev->data][a], room);
        }
        history.addEnd(room);
        ++visits; if (++unsaved_ >= 3) save();
    }
    int lastRoom() const { return history.isEmpty() ? -1 : history.back()->data; }
    // the last k rooms, oldest first - read by walking BACKWARDS through the doubly linked list
    DynArray<int> lastRooms(int k) const {
        DynArray<int> out; int n = 0;
        for (auto* c = history.back(); c && n < k; c = c->prev, ++n) out.push_back(c->data);
        out.reverse(); return out;
    }

    void forget() {
        for (int a = 0; a < NR; ++a) { start[a] = 0; for (int b = 0; b < NR; ++b) { t1[a][b] = 0; for (int c = 0; c < NR; ++c) t2[a][b][c] = 0; } }
        hide.clear(); scores.clear(); visits = 0; save();
    }

    // ---------------- hiding habits ----------------
    void recordHide(int closetKey) {
        hide.inorder([](const int&, double& v) { v *= 0.93; });
        double* cur = hide.find(closetKey);
        hide.insert(closetKey, (cur ? *cur : 0.0) + 1.0);
        save();
    }
    double hideShare(int closetKey) const {
        double total = 0; hide.inorder([&](const int&, double& v) { total += v; });
        double* v = hide.find(closetKey);
        return (total > 0 && v) ? *v / total : 0.0;
    }
    // closet the player hides in most (key), or -1
    int favouriteCloset(double* share = nullptr) const {
        int best = -1; double bv = 0, total = 0;
        hide.inorder([&](const int& k, double& v) { total += v; if (v > bv) { bv = v; best = k; } });
        if (share) *share = total > 0 ? bv / total : 0.0;
        return best;
    }

    // ---------------- adaptive difficulty (the formula itself lives in an expression tree, see game.hpp) ----------------
    void recordRun(double score, double secs) {
        if (secs < 5.0) return;
        scores.pushRearSliding(clampd(score, 0.0, 1.0));
    }
    double skill() const {                                                   // average of the recent scores, 0 if none yet
        if (scores.isEmpty()) return -1.0;
        double s = 0; for (std::size_t i = 0; i < scores.size(); ++i) s += scores.at(i);
        return s / scores.size();
    }

    // ---------------- predicting ----------------
    // Which room comes next, given the rooms visited so far (most recent last)? Returns room or -1, confidence in `conf`.
    int predict(const DynArray<int>& ctx, double& conf) {
        if (ctx.empty()) return -1;
        int cur = ctx[ctx.size() - 1];
        if (ctx.size() >= 2) {
            const double* row = t2[ctx[ctx.size() - 2]][cur];
            if (sum(row) >= 0.5) { int r = pick(row, cur, conf); if (r >= 0) return r; }
        }
        const double* row = t1[cur];
        if (sum(row) >= 0.5) return pick(row, cur, conf);
        return -1;
    }
    int startRoom() { double c; return pick(start, -1, c); }

    // ---------------- leaderboard ----------------
    void recordFinish(double seconds, bool escaped) {
        double score = escaped ? 10000.0 - seconds : seconds;                // any escape beats any death; faster is better
        board.insert(RunKey{score, ++runSeq}, RunRecord{seconds, escaped});
        save();
    }
    struct Row { double seconds; bool escaped; };
    DynArray<Row> topRuns(int n) const {
        DynArray<Row> out;
        board.reverseInorder([&](const RunKey&, RunRecord& r) { if (static_cast<int>(out.size()) < n) out.push_back(Row{r.seconds, r.escaped}); });
        return out;
    }

    // ---------------- saving / loading ----------------
    void save() {
        unsaved_ = 0;
        std::ostringstream o;
        o.setf(std::ios::fixed); o.precision(3);
        o << "LWBRAIN 2\n" << visits << ' ' << runs << ' ' << runSeq << '\n';
        for (int a = 0; a < NR; ++a) o << start[a] << ' '; o << '\n';
        for (int a = 0; a < NR; ++a) { for (int b = 0; b < NR; ++b) o << t1[a][b] << ' '; o << '\n'; }
        for (int a = 0; a < NR; ++a) for (int b = 0; b < NR; ++b) { for (int c = 0; c < NR; ++c) o << t2[a][b][c] << ' '; o << '\n'; }
        o << hide.size() << '\n'; hide.inorder([&](const int& k, double& v) { o << k << ' ' << v << '\n'; });
        o << scores.size() << '\n'; for (std::size_t i = 0; i < scores.size(); ++i) o << scores.at(i) << ' '; o << '\n';
        o << board.size() << '\n'; board.inorder([&](const RunKey& k, RunRecord& r) { o << k.seq << ' ' << r.seconds << ' ' << (r.escaped ? 1 : 0) << '\n'; });
        std::string text = o.str();
        Huffman::Bytes raw; for (char c : text) raw.push_back(static_cast<unsigned char>(c));
        Huffman::Bytes packed = Huffman::compress(raw);
        lastRawBytes = raw.size(); lastPackedBytes = packed.size(); lastRatio = Huffman::ratio(raw.size(), packed.size());
        std::ofstream f(path, std::ios::binary);
        if (f) f.write(reinterpret_cast<const char*>(packed.begin()), static_cast<std::streamsize>(packed.size()));
    }

    bool load() {
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;
        std::string blob((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        Huffman::Bytes packed, raw; for (char c : blob) packed.push_back(static_cast<unsigned char>(c));
        if (!Huffman::decompress(packed, raw)) return false;
        std::string text; for (unsigned char c : raw) text.push_back(static_cast<char>(c));
        std::istringstream in(text);
        std::string magic; int ver = 0;
        if (!(in >> magic >> ver) || magic != "LWBRAIN" || ver != 2) return false;
        // Parse into temporaries first: a half-readable file must not leave the brain half-loaded.
        RouteBrain tmp(*this, 0);
        if (!(in >> tmp.visits >> tmp.runs >> tmp.runSeq)) return false;
        for (int a = 0; a < NR; ++a) if (!(in >> tmp.start[a])) return false;
        for (int a = 0; a < NR; ++a) for (int b = 0; b < NR; ++b) if (!(in >> tmp.t1[a][b])) return false;
        for (int a = 0; a < NR; ++a) for (int b = 0; b < NR; ++b) for (int c = 0; c < NR; ++c) if (!(in >> tmp.t2[a][b][c])) return false;
        int n = 0; if (!(in >> n) || n < 0 || n > 5000) return false;
        for (int i = 0; i < n; ++i) { int k; double v; if (!(in >> k >> v)) return false; tmp.hide.insert(k, v); }
        if (!(in >> n) || n < 0 || n > 6) return false;
        for (int i = 0; i < n; ++i) { double v; if (!(in >> v)) return false; tmp.scores.pushRearSliding(clampd(v, 0, 1)); }
        if (!(in >> n) || n < 0 || n > 100000) return false;
        for (int i = 0; i < n; ++i) { int seq, esc; double secs; if (!(in >> seq >> secs >> esc)) return false; tmp.board.insert(RunKey{esc ? 10000.0 - secs : secs, seq}, RunRecord{secs, esc != 0}); }
        adopt(tmp);
        return true;
    }

private:
    Rng* rng_;
    int unsaved_ = 0;

    struct Blank {};
    RouteBrain(const RouteBrain& base, int) : path(base.path), rng_(base.rng_) {}      // empty brain used as a parse target
    RouteBrain(const RouteBrain&) = delete;
    RouteBrain& operator=(const RouteBrain&) = delete;
    void adopt(RouteBrain& o) {
        visits = o.visits; runs = o.runs; runSeq = o.runSeq;
        std::memcpy(start, o.start, sizeof start); std::memcpy(t1, o.t1, sizeof t1); std::memcpy(t2, o.t2, sizeof t2);
        hide.clear(); o.hide.inorder([&](const int& k, double& v) { hide.insert(k, v); });
        scores.clear(); for (std::size_t i = 0; i < o.scores.size(); ++i) scores.insertRear(o.scores.at(i));
        board.clear(); o.board.inorder([&](const RunKey& k, RunRecord& r) { board.insert(k, r); });
    }

    static double sum(const double* row) { double s = 0; for (int i = 0; i < NR; ++i) s += row[i]; return s; }
    static void bump(double* row, int i) { for (int k = 0; k < NR; ++k) row[k] *= DECAY; row[i] += 1.0; }
    // Weighted random choice; squaring the counts sharpens the choice towards habits.
    int pick(const double* row, int banned, double& conf) {
        double w[NR], tot = 0;
        for (int i = 0; i < NR; ++i) { w[i] = row[i] * row[i]; if (i == banned) w[i] = 0; tot += w[i]; }
        if (tot <= 0) return -1;
        double r = rng_->rand01() * tot;
        for (int i = 0; i < NR; ++i) { r -= w[i]; if (r <= 0 && w[i] > 0) { conf = row[i] / std::max(sum(row), 1e-9); return i; } }
        return -1;
    }
};

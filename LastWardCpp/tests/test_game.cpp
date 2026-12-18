// Headless tests of the game rules. Build: g++ -std=c++17 -O2 -fsanitize=address,undefined -I.. test_game.cpp -o test_game
#include <cstdio>
#include <cstdlib>
#include "../game/game.hpp"

static int checks = 0, failed = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++failed; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static const char* SAVE = "/tmp/lw_test_brain.lwb";

static void fresh() { std::remove(SAVE); }
static int closetNear(Level& lv, int tx, int ty) { int best = 0; double bd = 1e9; for (std::size_t i = 0; i < lv.closets.size(); ++i) { double d = std::hypot(lv.closets[i].x - tx, lv.closets[i].y - ty); if (d < bd) { bd = d; best = int(i); } } return best; }

int main() {
    // ---------------- levels: generation + validation + pathfinding ----------------
    { int bad = 0; for (unsigned seed = 1; seed <= 60; ++seed) {
          Rng r(seed); Level lv(r);
          DynArray<int> comp; int nc = lv.tiles.connectedComponents(comp); if (nc != 1) ++bad;
          if (lv.keys.size() != TOTAL_KEYS || lv.closets.size() != 20 || lv.rooms.size() != 8 || lv.roomTargets.size() != 8) ++bad;
          for (const IVec& t : lv.roomTargets) if (!t.valid()) ++bad;
      }
      CHECK(bad == 0); }
    { Rng r(5); Level lv(r);
      IVec a{3, 17}, b{55, 30 - 0};
      IVec goal = lv.roomTargets[7];
      DynArray<Vec2> p1 = lv.bfsPath(a, goal), p2 = lv.dijkstraPath(a, goal);
      CHECK(!p1.empty() && !p2.empty());
      auto valid = [&](const DynArray<Vec2>& p, IVec start) { IVec prev = start; for (const Vec2& v : p) { IVec t{int(v.x / TILE), int(v.y / TILE)}; if (!lv.walkable(t.x, t.y) || std::abs(t.x - prev.x) + std::abs(t.y - prev.y) != 1) return false; prev = t; } return prev == goal; };
      CHECK(valid(p1, a) && valid(p2, a));
      auto cost = [&](const DynArray<Vec2>& p, IVec start) { double c = 0; IVec prev = start; auto wall = [&](IVec t) { return (!lv.walkable(t.x + 1, t.y) || !lv.walkable(t.x - 1, t.y) || !lv.walkable(t.x, t.y + 1) || !lv.walkable(t.x, t.y - 1)) ? 0.25 : 0.0; };
          for (const Vec2& v : p) { IVec t{int(v.x / TILE), int(v.y / TILE)}; c += 1.0 + wall(prev) + wall(t); prev = t; } return c; };
      CHECK(cost(p2, a) <= cost(p1, a) + 1e-9);                         // Dijkstra is never more expensive than BFS under the same weights
      CHECK(lv.bfsPath(a, a).empty());
      CHECK(lv.bfsPath(a, IVec{0, 0}).empty());                         // unreachable / solid goal -> empty, no crash
      CHECK(!lv.bfsPath(IVec{27, 6}, a).empty());                       // start on a closet tile (not walkable) is nudged to a neighbour
      CHECK(lv.places.vertexCount() == 17 && lv.places.isSparse() && lv.places.isConnected() && lv.places.edgeCount() == 16);
      DynArray<WeightedEdge> mst; double w = lv.places.primMST(mst); CHECK(mst.size() == 16 || mst.size() == 16 - 0); CHECK(w > 0);
      CHECK(lv.hierarchy.findByName("Hospital") != nullptr && lv.locationText(lv.center(6, 8).x, lv.center(6, 8).y).find("North Wing") != std::string::npos);
      CHECK(lv.locationText(lv.center(20, 17).x, lv.center(20, 17).y) == "Corridor");
      int cl = 0; for (int i = 0; i < 8; ++i) cl += lv.closetsInRoom(i); CHECK(cl > 0 && cl <= 20);
      CHECK(lv.roomName(0) == "N1" && lv.roomName(1) == "S1" && lv.roomName(7) == "S4"); }

    // ---------------- brain: learns routes, hiding, skill, leaderboard, saving ----------------
    { fresh(); Rng rng(1); RouteBrain b(SAVE, &rng);
      for (int lap = 0; lap < 6; ++lap) for (int r : {0, 3, 5, 0, 3, 5}) b.record(r);
      double conf = 0; int hits[NR] = {0};
      for (int i = 0; i < 400; ++i) { DynArray<int> ctx; ctx.push_back(0); ctx.push_back(3); int p = b.predict(ctx, conf); if (p >= 0) ++hits[p]; }
      CHECK(hits[5] > 380);                                                // 0 -> 3 is always followed by 5
      DynArray<int> last = b.lastRooms(2); CHECK(last.size() == 2 && last[0] == 3 && last[1] == 5 && b.lastRoom() == 5);
      DynArray<int> none; CHECK(b.predict(none, conf) == -1);
      DynArray<int> unseen; unseen.push_back(7); CHECK(b.predict(unseen, conf) == -1);
      // order-2 beats order-1 when a room is entered from different sides
      fresh(); RouteBrain c(SAVE, &rng); for (int lap = 0; lap < 8; ++lap) { c.history.clear(); for (int r : {1, 2, 3}) c.record(r); c.history.clear(); for (int r : {4, 2, 6}) c.record(r); }
      int to3 = 0, to6 = 0; for (int i = 0; i < 300; ++i) { DynArray<int> x; x.push_back(1); x.push_back(2); int p = c.predict(x, conf); to3 += p == 3; DynArray<int> y; y.push_back(4); y.push_back(2); p = c.predict(y, conf); to6 += p == 6; }
      CHECK(to3 == 300 && to6 == 300);
      // hiding habits
      for (int i = 0; i < 5; ++i) c.recordHide(100); c.recordHide(200);
      CHECK(c.hideShare(100) > 0.7 && c.hideShare(200) < 0.3 && c.hideShare(999) == 0.0 && c.favouriteCloset() == 100);
      // adaptive difficulty window
      CHECK(c.skill() < 0); for (int i = 0; i < 9; ++i) c.recordRun(1.0, 60); CHECK(c.scores.size() == 6 && std::abs(c.skill() - 1.0) < 1e-9);
      c.recordRun(0.0, 2.0); CHECK(c.scores.size() == 6 && std::abs(c.skill() - 1.0) < 1e-9);                 // runs under 5 s are ignored
      // leaderboard: escapes outrank deaths, faster escape outranks slower, longer survival outranks shorter
      c.recordFinish(30, false); c.recordFinish(100, false); c.recordFinish(200, true); c.recordFinish(150, true);
      DynArray<RouteBrain::Row> top = c.topRuns(3); CHECK(top.size() == 3 && top[0].escaped && top[0].seconds == 150 && top[1].seconds == 200 && !top[2].escaped && top[2].seconds == 100);
      CHECK(c.board.size() == 4 && c.board.height() >= 2);
      // saving: round trip through Huffman compression
      c.save(); CHECK(c.lastPackedBytes < c.lastRawBytes && c.lastRatio < 0.5);
      RouteBrain d(SAVE, &rng); CHECK(d.visits == c.visits && d.runs == c.runs && d.board.size() == 4 && std::abs(d.hideShare(100) - c.hideShare(100)) < 1e-2 && d.scores.size() == 6);
      DynArray<int> ctx2; ctx2.push_back(1); ctx2.push_back(2); CHECK(d.predict(ctx2, conf) == 3);
      d.forget(); CHECK(d.visits == 0 && d.hide.isEmpty() && d.scores.isEmpty()); }
    { // corrupt / truncated / foreign save files must be ignored, never crash
      fresh(); Rng rng(2); { RouteBrain b(SAVE, &rng); b.record(1); b.record(2); b.record(3); b.save(); }
      std::string blob; { std::ifstream f(SAVE, std::ios::binary); blob.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()); }
      CHECK(blob.size() > 20);
      for (std::size_t keep : {std::size_t(0), std::size_t(3), blob.size() / 2, blob.size() - 1}) { std::ofstream(SAVE, std::ios::binary).write(blob.data(), keep); RouteBrain b(SAVE, &rng); CHECK(b.visits == 0); }
      { std::string bad = blob; for (std::size_t i = 20; i < bad.size(); i += 7) bad[i] ^= 0x5A; std::ofstream(SAVE, std::ios::binary).write(bad.data(), bad.size()); RouteBrain b(SAVE, &rng); (void)b; CHECK(true); }
      { std::ofstream(SAVE) << "{\"this\": \"is the old json save\"}"; RouteBrain b(SAVE, &rng); CHECK(b.visits == 0); } }

    // ---------------- formulas ----------------
    { fresh(); Game g(SAVE, 3); CHECK(std::abs(g.aggression() - 1.0) < 1e-9);                                   // no history -> x1.00
      CHECK(g.formulaChase().toPostfix() == "122 7 keys * + aggr *" && g.formulaSkill().toInfix() == "0.85 + (0.45 * skill)");
      CHECK(std::abs(g.patrolSpeed() - 62.0) < 1e-9 && std::abs(g.chaseSpeed() - 122.0) < 1e-9);
      for (int i = 0; i < 6; ++i) g.brain.recordRun(0.0, 30); CHECK(std::abs(g.aggression() - 0.85) < 1e-9 && g.chaseSpeed() < 122);        // plays badly -> easier
      for (int i = 0; i < 6; ++i) g.brain.recordRun(1.0, 30); CHECK(std::abs(g.aggression() - 1.30) < 1e-9 && g.chaseSpeed() > 122);        // escapes -> harder
      g.inventory.insertEnd(0); g.inventory.insertEnd(1); g.inventory.insertEnd(2); g.inventory.insertEnd(3);
      for (int i = 0; i < 6; ++i) g.brain.recordRun(1.0, 30); CHECK(g.chaseSpeed() <= MONSTER_MAX_SPEED + 1e-9);                           // capped
      CHECK(g.decisionTree().isProper() && g.decisionTree().internalNodes() == 6 && g.decisionTree().externalNodes() == 7);
      DynArray<int> order = g.objectiveOrder; CHECK(order.size() == 7 && order[0] == 0 && order[6] == 6 && !g.objectives.hasCycle()); }

    // ---------------- decision tree truth table ----------------
    { fresh(); Game g(SAVE, 3); const auto& t = g.decisionTree();
      CHECK(t.decide(MonsterCtx{true, true, 100, 0}) == Act::BeginSearch);
      CHECK(t.decide(MonsterCtx{true, false, 100, 0}) == Act::Continue);
      CHECK(t.decide(MonsterCtx{false, false, 399, 0}) == Act::StartChase);
      CHECK(t.decide(MonsterCtx{false, false, 401, 0}) == Act::Continue);
      CHECK(t.decide(MonsterCtx{false, true, 300, 0}) == Act::KeepChasing);
      CHECK(t.decide(MonsterCtx{false, true, 500, 2.0}) == Act::KeepChasing);
      CHECK(t.decide(MonsterCtx{false, true, 700, 3.5}) == Act::GiveUp); }

    // ---------------- monster patrols the learned route ----------------
    { fresh(); Game g(SAVE, 11); g.startRun(); Level& lv = *g.level; Monster& m = g.monster; Player& p = g.player;
      for (int lap = 0; lap < 12; ++lap) for (int r : {7, 2, 4, 1}) g.brain.record(r);        // you always go S4 -> N2 -> N3 -> S1 -> S4 ...
      p.hidden = true; Vec2 far = Level::center(3, 17); p.x = far.x; p.y = far.y;             // you are out of the way (and hidden: no chase)
      m.state = MState::Patrol; Vec2 st = Level::center(lv.roomTargets[7].x, lv.roomTargets[7].y); m.x = st.x; m.y = st.y; m.ctx.clear(); m.ctx.insertRear(7);
      int lastPlan = -2, follows = 0, picks = 0; int prevRoom = 7; Input in;
      for (int f = 0; f < 60 * 900 && picks < 40; ++f) {
          g.update(1 / 60.0, in); if (g.state != State::Play) break;
          if (m.planRoom != lastPlan || (m.planWhy == "already there")) {
              if (m.planRoom >= 0 && m.planRoom != lastPlan) { ++picks; int expect = prevRoom == 7 ? 2 : prevRoom == 2 ? 4 : prevRoom == 4 ? 1 : 7; if (m.planRoom == expect) ++follows; prevRoom = m.planRoom; }
              lastPlan = m.planRoom; }
      }
      std::printf("   patrol picks: %d, followed the learned order: %d\n", picks, follows);
      CHECK(picks >= 15 && follows >= picks * 0.6); }

    // ---------------- closet search tries your favourite hiding place first ----------------
    { fresh(); Game g(SAVE, 21); g.startRun(); Level& lv = *g.level; Player& p = g.player; Monster& m = g.monster;
      int fav = closetNear(lv, 22, 16), other = closetNear(lv, 15, 18);
      IVec favC = lv.closets[fav], othC = lv.closets[other];
      for (int i = 0; i < 6; ++i) g.brain.recordHide(Game::closetKey(favC));
      Vec2 pc = Level::center(favC.x, favC.y + (lv.walkable(favC.x, favC.y + 1) ? 1 : -1)); p.x = pc.x; p.y = pc.y;
      p.hidden = true; p.closet = favC;
      Vec2 mc = Level::center(35, 17); m.x = mc.x; m.y = mc.y; m.state = MState::Chase; m.lostT = 0;
      g.update(1 / 60.0, Input());
      CHECK(m.state == MState::Search && m.searchList.size() >= 3 && m.searchList[0] == favC);
      (void)othC;
      // with no hiding history the order is purely "nearest first"
      fresh(); Game g2(SAVE, 21); g2.startRun(); g2.player.x = pc.x; g2.player.y = pc.y; g2.player.hidden = true; g2.player.closet = favC; g2.monster.x = mc.x; g2.monster.y = mc.y; g2.monster.state = MState::Chase;
      g2.update(1 / 60.0, Input()); CHECK(g2.monster.state == MState::Search && g2.monster.searchList.size() >= 3);
      Vec2 first = Level::center(g2.monster.searchList[0].x, g2.monster.searchList[0].y); Vec2 later = Level::center(g2.monster.searchList[2].x, g2.monster.searchList[2].y);
      CHECK(std::hypot(first.x - g2.player.x, first.y - g2.player.y) <= std::hypot(later.x - g2.player.x, later.y - g2.player.y)); }

    // ---------------- interception: it aims AHEAD of a runner who is out of sight ----------------
    { fresh(); Game g(SAVE, 31); g.startRun(); Level& lv = *g.level; Player& p = g.player; Monster& m = g.monster;
      Vec2 pc = Level::center(30, 17); p.x = pc.x; p.y = pc.y; p.vx = 150; p.vy = 0; p.hidden = false;
      Vec2 mc = Level::center(8, 17); m.x = mc.x; m.y = mc.y; m.state = MState::Chase; m.repath = 0; m.path.clear();
      // not in sight at 22 tiles; chase must still be on (we are beyond 10 m so force the state, as after losing sight)
      g.update(1 / 600.0, Input());
      std::printf("   chase aims at: %s\n", m.chaseWhy.c_str());
      CHECK(m.chaseWhy.find("ahead of you") != std::string::npos || m.chaseWhy.find("usual next room") != std::string::npos);
      CHECK(!m.path.isEmpty()); (void)lv; }

    // ---------------- full-game soak: random players, many seeds, invariants hold ----------------
    { int wins = 0, deaths = 0, timeouts = 0, maxSounds = 0; unsigned long frames = 0;
      for (unsigned seed = 1; seed <= 12; ++seed) {
          fresh(); Game g(SAVE, seed * 977); g.startRun(); Rng bot(seed); Input in; double heading = 0;
          for (int f = 0; f < 60 * 240 && g.state == State::Play; ++f) {
              if (f % 45 == 0) heading = bot.uniform(0, 2 * kPI);
              in.dx = std::cos(heading); in.dy = std::sin(heading); in.aim = heading; in.hidePressed = (f % 300 == 299);
              // simple greedy: steer toward the nearest uncollected key / the exit once all keys are in
              Level& lv = *g.level; Vec2 tgt{-1, -1};
              if (g.keysGot() < TOTAL_KEYS) { double bd = 1e9; for (const KeyItem& k : lv.keys) if (!k.got) { double d = std::hypot(k.x - g.player.x, k.y - g.player.y); if (d < bd) { bd = d; tgt = Vec2{k.x, k.y}; } } }
              else tgt = Level::center(lv.exitTile.x, lv.exitTile.y + 1);
              if (tgt.x >= 0 && (f / 45) % 3 != 0) { double a = std::atan2(tgt.y - g.player.y, tgt.x - g.player.x); in.dx = std::cos(a); in.dy = std::sin(a); in.aim = a; }
              g.update(1 / 60.0, in); ++frames;
              Player& p = g.player; Monster& m = g.monster;
              CHECK(!lv.blockedBox(p.x, p.y, PLAYER_R - 1)); CHECK(!std::isnan(m.x) && !std::isnan(m.y) && !std::isnan(p.x));
              if (!lv.walkable(int(m.x / TILE), int(m.y / TILE)) && m.state == MState::Patrol) { CHECK(false); }
              maxSounds = std::max(maxSounds, int(g.sounds.size())); while (!g.sounds.isEmpty()) g.sounds.dequeue();
          }
          if (g.state == State::Win) ++wins; else if (g.state == State::Dead) ++deaths; else ++timeouts;
      }
      std::printf("   soak: %lu frames, %d escaped, %d died, %d timed out, peak queued sounds %d\n", frames, wins, deaths, timeouts, maxSounds);
      CHECK(wins + deaths + timeouts == 12 && maxSounds < 256 && deaths > 0); }

    // ---------------- win / death flow + restart ----------------
    { fresh(); Game g(SAVE, 41); g.startRun(); Level& lv = *g.level;
      for (int i = 0; i < TOTAL_KEYS; ++i) { g.player.x = lv.keys[i].x; g.player.y = lv.keys[i].y; g.monster.x = Level::center(55, 17).x; g.monster.y = Level::center(55, 17).y; g.update(1 / 60.0, Input()); }
      CHECK(g.keysGot() == TOTAL_KEYS && g.objectiveDone(5) && !g.objectiveDone(6));
      Vec2 ex = Level::center(lv.exitTile.x, lv.exitTile.y + 1); g.player.x = ex.x; g.player.y = ex.y; g.update(1 / 60.0, Input());
      CHECK(g.state == State::Win && g.objectiveDone(6) && g.brain.board.size() == 1);
      g.startRun(); CHECK(g.state == State::Play && g.keysGot() == 0 && g.brain.runs >= 2);
      g.monster.x = g.player.x + 5; g.monster.y = g.player.y; g.player.hidden = false; g.update(1 / 60.0, Input()); CHECK(g.state == State::Dead && !g.deathText.empty());
      g.update(1.0, Input()); CHECK(g.deadT > 0.9); CHECK(g.brain.board.size() == 2); }
    { fresh(); Game g(SAVE, 51); g.startRun(); g.player.x = Level::center(30, 17).x; g.player.y = Level::center(30, 17).y; g.monster.x = Level::center(55, 17).x; g.monster.y = Level::center(55, 17).y;
      g.toggleHide(); CHECK(!g.player.hidden);                                                     // no closet nearby
      Vec2 c = Level::center(g.level->closets[0].x, g.level->closets[0].y); g.player.x = c.x; g.player.y = c.y + 20;
      int ci = g.level->nearestCloset(g.player.x, g.player.y); if (ci >= 0) { g.toggleHide(); CHECK(g.player.hidden); g.toggleHide(); CHECK(!g.player.hidden); } }

    std::remove(SAVE);
    std::printf("%d checks, %d failed\n", checks, failed);
    std::printf(failed ? "GAME TESTS FAILED\n" : "GAME TESTS PASSED\n");
    return failed ? 1 : 0;
}

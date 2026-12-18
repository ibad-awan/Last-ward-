// diagnostics.hpp - text for the in-game debug panels (F3 = monster brain, F5 = data structures at work).
#pragma once
#include <cstdio>
#include "game.hpp"

inline std::string fmtf(const char* f, double a = 0, double b = 0, double c = 0) { char buf[256]; std::snprintf(buf, sizeof buf, f, a, b, c); return buf; }

inline std::string roomList(Level& lv, const DynArray<int>& ids) {
    std::string s; for (std::size_t i = 0; i < ids.size(); ++i) { if (i) s += " > "; s += lv.roomName(ids[i]); } return s.empty() ? "-" : s;
}

// F3: what the monster has learned and what it is thinking
inline DynArray<std::string> brainLines(Game& g) {
    DynArray<std::string> L; Level& lv = *g.level; RouteBrain& b = g.brain; Monster& m = g.monster;
    L.push_back("MONSTER BRAIN   F3 hide  F4 forget  F5 data structures");
    L.push_back(fmtf("room visits learned : %.0f   runs: %.0f", b.visits, b.runs));
    L.push_back("your route (now)    : " + roomList(lv, b.lastRooms(6)));
    DynArray<int> walked; for (std::size_t i = 0; i < m.ctx.size(); ++i) walked.push_back(m.ctx.at(i));
    L.push_back("monster walked      : " + roomList(lv, walked));
    L.push_back("monster plan        : " + (m.planRoom >= 0 ? lv.roomName(m.planRoom) : std::string("-")) + "  [" + m.planWhy + "]  queued: " + std::to_string(m.patrolPlan.size()));
    static const char* st[] = {"patrol", "chase", "search"};
    L.push_back(std::string("monster state       : ") + st[static_cast<int>(m.state)] + "   decision: " + m.decision);
    L.push_back("chase aims at       : " + m.chaseWhy);
    double share = 0; int fav = b.favouriteCloset(&share);
    L.push_back("your hiding habit   : " + (fav < 0 ? std::string("-") : "closet " + std::to_string(fav % Level::W) + "," + std::to_string(fav / Level::W) + fmtf("  %.0f%%", share * 100)));
    std::string chk = "-"; if (m.state == MState::Search) { chk.clear(); for (const IVec& c : m.searchList) chk += "(" + std::to_string(c.x) + "," + std::to_string(c.y) + ") "; }
    L.push_back("closet search order : " + chk);
    L.push_back(fmtf("aggression          : x%.2f  (from %.0f past runs)", g.aggression(), double(b.scores.size())));
    return L;
}

// F5: the data structures doing real work right now
inline DynArray<std::string> dsaLines(Game& g) {
    DynArray<std::string> L; Level& lv = *g.level; RouteBrain& b = g.brain;
    L.push_back("DATA STRUCTURES AT WORK   (F5 hide)");
    L.push_back("tile Graph (adj. list)  : " + lv.validation);
    L.push_back("   " + std::to_string(lv.tiles.vertexCount()) + " vertices, " + std::to_string(lv.tiles.edgeCount()) + " edges - " + (lv.tiles.isSparse() ? "sparse" : "dense") + ": the list holds " + std::to_string(lv.tiles.listEntries()) + " entries, a matrix would need " + std::to_string(lv.tiles.matrixCells()) + " cells");
    DynArray<WeightedEdge> mst; double mw = lv.places.primMST(mst);
    L.push_back("places Graph (rooms+junctions): " + std::to_string(lv.places.vertexCount()) + " vertices, " + std::to_string(lv.places.edgeCount()) + " edges, MST " + std::to_string(static_cast<int>(mw / TILE)) + " m of corridor");
    int here = lv.placeAt(g.player.x, g.player.y); DynArray<double> dist; DynArray<int> pred; lv.places.dijkstra(here, dist, pred);
    int far = 0; for (int v = 0; v < lv.places.vertexCount(); ++v) if (dist[v] > dist[far]) far = v;
    DynArray<int> route = Graph::reportPath(pred, here, far); std::string rs; for (std::size_t i = 0; i < route.size(); ++i) { if (i) rs += " > "; rs += lv.placeName(route[i]); }
    L.push_back("Dijkstra from you to the farthest place: " + rs + " (" + std::to_string(static_cast<int>(dist[far] / TILE)) + " m)");
    std::string ord; for (int v : g.objectiveOrder) { ord += g.objectiveDone(v) ? "[x] " : "[ ] "; ord += Game::objectiveName(v); ord += "  "; }
    L.push_back("objectives (topological sort of a DAG): " + ord);
    const ExprTree& f = g.formulaChase();
    L.push_back("chase speed formula     : " + f.toInfix() + "   postfix: " + f.toPostfix());
    L.push_back("   expression tree: " + std::to_string(f.nodeCount()) + " nodes, " + std::to_string(f.internalNodes()) + " operators (internal), " + std::to_string(f.externalNodes()) + " operands (external), height " + std::to_string(f.height()));
    const auto& t = g.decisionTree();
    L.push_back("decision tree           : " + std::to_string(t.internalNodes()) + " questions, " + std::to_string(t.externalNodes()) + " decisions, proper=" + (t.isProper() ? "yes" : "no") + ", height " + std::to_string(t.height()));
    GeneralTree::Node* root = lv.hierarchy.root();
    L.push_back("hospital general tree   : " + std::to_string(GeneralTree::subtreeSize(root)) + " nodes, height " + std::to_string(GeneralTree::height(root)) + "; you are in: " + lv.locationText(g.player.x, g.player.y));
    L.push_back("brain BST (runs)        : " + std::to_string(b.board.size()) + " runs, height " + std::to_string(b.board.height()) + "; hide-habit BST: " + std::to_string(b.hide.size()) + " closets");
    L.push_back("save file (Huffman)     : " + std::to_string(b.lastRawBytes) + " -> " + std::to_string(b.lastPackedBytes) + " bytes (" + std::to_string(static_cast<int>(b.lastRatio * 100)) + "%)");
    L.push_back("queues                  : " + std::to_string(g.monster.path.size()) + " waypoints, " + std::to_string(g.monster.patrolPlan.size()) + " planned rooms, " + std::to_string(g.sounds.size()) + " sounds waiting; inventory list: " + std::to_string(g.inventory.getLength()) + " keys");
    unsigned long long calls = 0; unsigned long long f20 = fibRecursive(20, &calls);
    L.push_back("recursion               : 4! = " + std::to_string(factorial(4)) + " key orders; fib(20)=" + std::to_string(f20) + " took " + std::to_string(calls) + " calls recursively (O(2^n)) vs 20 steps iteratively");
    return L;
}

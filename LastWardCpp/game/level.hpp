// level.hpp - the hospital: tile grid, pathfinding graphs, room hierarchy
//
// DSA used here
//   Graph (adjacency list, no matrix)    : one vertex per walkable tile, edges between neighbouring tiles
//   BFS + path reporting (Lecture 18)    : shortest path in steps (patrol, closet search)
//   Dijkstra (Lecture 20)                : cheapest path when tiles next to walls cost extra (chase)
//   DFS / connected components (21, 22)  : validate that every key, closet and the exit can be reached
//   Graph of "places" (rooms + corridor junctions) with Euclidean weights, MST, Dijkstra path reporting
//   General tree, first-child/next-sibling (Lecture 14): Hospital > Wing > Room > Closet/Key
#pragma once
#include <cstdio>
#include "../dsa/dsa.hpp"
#include "core.hpp"

using namespace dsa;

struct Room { bool top; int x0, y0, x1, y1; };
struct KeyItem { double x, y; bool got; };

class Level {
public:
    static constexpr int W = 60, H = 36;
    char grid[H][W];
    DynArray<Room> rooms;
    DynArray<IVec> closets;
    DynArray<KeyItem> keys;
    DynArray<IVec> waypoints;        // places the monster wanders to when it has nothing learned
    DynArray<IVec> roomTargets;      // walkable tile nearest the middle of each room
    IVec exitTile{28, 1}, playerStart{3, 17}, monsterStart{55, 17};

    // graphs
    Graph tiles;                     // walkable tiles
    int tileId[H][W];
    DynArray<IVec> idTile;
    Graph places;                    // rooms (0..7) + corridor junctions (8..16)
    DynArray<IVec> placeTile;
    GeneralTree hierarchy;           // Hospital > wings > rooms > closets / keys
    std::string validation;          // human-readable result of the DFS / components check

    explicit Level(Rng& rng) {
        for (int tries = 0; tries < 30; ++tries) {
            reset();
            build(rng);
            placeKeys(rng);
            buildWaypoints();
            buildTileGraph();
            if (validate()) break;                      // otherwise generate another hospital
        }
        buildPlaces();
        buildHierarchy();
    }

    // ----- queries (identical rules to the Python version)
    static Vec2 center(int tx, int ty) { return Vec2{tx * double(TILE) + TILE / 2.0, ty * double(TILE) + TILE / 2.0}; }
    bool walkable(int tx, int ty) const { return tx >= 0 && tx < W && ty >= 0 && ty < H && grid[ty][tx] == '.'; }
    static bool isSolidChar(char c) { return c == '#' || c == 'C' || c == 'B' || c == 'E'; }
    bool solidAt(double x, double y) const {
        int tx = static_cast<int>(std::floor(x / TILE)), ty = static_cast<int>(std::floor(y / TILE));
        if (tx < 0 || ty < 0 || tx >= W || ty >= H) return true;
        return isSolidChar(grid[ty][tx]);
    }
    bool blockedBox(double x, double y, double r) const {
        for (int tx = static_cast<int>(std::floor((x - r) / TILE)); tx <= static_cast<int>(std::floor((x + r) / TILE)); ++tx)
            for (int ty = static_cast<int>(std::floor((y - r) / TILE)); ty <= static_cast<int>(std::floor((y + r) / TILE)); ++ty)
                if (tx < 0 || ty < 0 || tx >= W || ty >= H || isSolidChar(grid[ty][tx])) return true;
        return false;
    }
    Vec2 move(double x, double y, double dx, double dy, double r) const {
        if (!blockedBox(x + dx, y, r)) x += dx;
        if (!blockedBox(x, y + dy, r)) y += dy;
        return Vec2{x, y};
    }
    bool los(double x1, double y1, double x2, double y2) const {
        double d = std::hypot(x2 - x1, y2 - y1);
        int n = static_cast<int>(d / 10) + 1;
        for (int i = 1; i < n; ++i) { double t = double(i) / n; if (solidAt(x1 + (x2 - x1) * t, y1 + (y2 - y1) * t)) return false; }
        return true;
    }
    int roomAt(double x, double y) const {                         // index of the room containing the pixel, or -1 (corridor)
        int tx = static_cast<int>(std::floor(x / TILE)), ty = static_cast<int>(std::floor(y / TILE));
        for (std::size_t i = 0; i < rooms.size(); ++i) if (rooms[i].x0 <= tx && tx <= rooms[i].x1 && rooms[i].y0 <= ty && ty <= rooms[i].y1) return static_cast<int>(i);
        return -1;
    }
    std::string roomName(int i) const { return std::string(rooms[i].top ? "N" : "S") + std::to_string(i / 2 + 1); }
    int nearestCloset(double x, double y, double maxd = 58) const {    // index into `closets` or -1
        int best = -1; double bd = maxd;
        for (std::size_t i = 0; i < closets.size(); ++i) {
            Vec2 c = center(closets[i].x, closets[i].y); double d = std::hypot(c.x - x, c.y - y);
            if (d < bd) { best = static_cast<int>(i); bd = d; }
        }
        return best;
    }
    IVec closetStand(IVec c) const {                               // walkable tile next to a closet
        static const int dd[4][2] = {{0, 1}, {0, -1}, {-1, 0}, {1, 0}};
        for (auto& d : dd) if (walkable(c.x + d[0], c.y + d[1])) return IVec{c.x + d[0], c.y + d[1]};
        return IVec{};
    }
    int closetIndexAt(IVec c) const { for (std::size_t i = 0; i < closets.size(); ++i) if (closets[i] == c) return static_cast<int>(i); return -1; }

    // ----- pathfinding on the tile graph. Both return pixel centres of every tile on the way (start excluded).
    DynArray<Vec2> bfsPath(IVec start, IVec goal) const { return route(start, goal, false); }
    DynArray<Vec2> dijkstraPath(IVec start, IVec goal) const { return route(start, goal, true); }

    // ----- places graph helpers
    int placeAt(double x, double y) const {                         // vertex of `places` closest to a pixel position
        int r = roomAt(x, y); if (r >= 0) return r;
        int best = 0; double bd = 1e18;
        for (std::size_t i = 8; i < placeTile.size(); ++i) { Vec2 c = center(placeTile[i].x, placeTile[i].y); double d = std::hypot(c.x - x, c.y - y); if (d < bd) { bd = d; best = static_cast<int>(i); } }
        return best;
    }
    std::string placeName(int v) const {
        if (v < static_cast<int>(rooms.size())) return roomName(v);
        static const char* corridor[] = {"H1", "H2", "H3", "H4", "H5", "V1", "V2", "V3", "V4"};
        return corridor[v - 8];
    }
    // "Wing > room" text for the HUD, from the general tree (ancestors + depth)
    std::string locationText(double x, double y) const {
        int r = roomAt(x, y);
        if (r < 0) return "Corridor";
        GeneralTree::Node* n = hierarchy.findByTag(r);
        if (!n) return roomName(r);
        return n->parent->name + " > " + n->name;
    }
    int closetsInRoom(int r) const {                                // subtree size of the room node minus keys/itself
        GeneralTree::Node* n = hierarchy.findByTag(r); if (!n) return 0;
        int c = 0; for (GeneralTree::Node* k = n->firstChild; k; k = k->nextSibling) if (k->tag >= 1000 && k->tag < 2000) ++c; return c;
    }

private:
    void reset() {
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) grid[y][x] = '#';
        rooms.clear(); closets.clear(); keys.clear(); waypoints.clear(); roomTargets.clear();
    }
    void carve(int x0, int y0, int x1, int y1) { for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) grid[y][x] = '.'; }
    void setIf(int x, int y, char c) { if (x >= 0 && x < W && y >= 0 && y < H && grid[y][x] == '.') grid[y][x] = c; }

    void build(Rng& rng) {
        carve(2, 16, 57, 18);                       // long horizontal corridor
        carve(27, 2, 29, 33);                       // long vertical corridor
        grid[1][28] = 'E';                          // exit door
        const int spans[4][2] = {{2, 10}, {13, 24}, {32, 43}, {46, 57}};
        for (auto& s : spans) {
            int x0 = s[0], x1 = s[1], cx = (x0 + x1) / 2;
            carve(x0, 3, x1, 13); carve(cx, 14, cx + 1, 15); rooms.push_back(Room{true, x0, 3, x1, 13});
            carve(x0, 21, x1, 32); carve(cx, 19, cx + 1, 20); rooms.push_back(Room{false, x0, 21, x1, 32});
        }
        for (const Room& r : rooms) {               // furniture hugs the walls so nothing can block a path
            int far = r.top ? r.y0 : r.y1, step = r.top ? 1 : -1;
            int corner = rng.randint(0, 1) ? r.x1 : r.x0;
            setIf(corner, far, 'C');
            const int bxs[4] = {r.x0 + 2, r.x0 + 3, r.x1 - 3, r.x1 - 2};
            for (int bx : bxs) if (bx != corner) setIf(bx, far, 'B');
            int mid = far + step * 4;
            for (int x : {r.x0, r.x1}) { setIf(x, mid, 'B'); setIf(x, mid + step, 'B'); }
        }
        for (int x : {10, 23, 33, 46}) setIf(x, 16, 'C');
        for (int x : {3, 15, 42, 55}) setIf(x, 18, 'C');
        setIf(27, 6, 'C'); setIf(29, 11, 'C'); setIf(27, 25, 'C'); setIf(29, 30, 'C');
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (grid[y][x] == 'C') closets.push_back(IVec{x, y});
    }

    void placeKeys(Rng& rng) {
        int pool[8]; for (int i = 0; i < 8; ++i) pool[i] = i;
        for (int i = 7; i > 0; --i) std::swap(pool[i], pool[rng.randint(0, i)]);          // random sample without replacement
        for (int k = 0; k < TOTAL_KEYS; ++k) {
            const Room& r = rooms[pool[k]];
            for (int t = 0; t < 200; ++t) {
                int x = rng.randint(r.x0 + 1, r.x1 - 1), y = rng.randint(r.y0 + 1, r.y1 - 1);
                if (grid[y][x] == '.') { keys.push_back(KeyItem{x * double(TILE) + TILE / 2.0, y * double(TILE) + TILE / 2.0, false}); break; }
            }
        }
    }

    void buildWaypoints() {
        for (const Room& r : rooms) { IVec c{(r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2}; if (walkable(c.x, c.y)) waypoints.push_back(c); }
        static const int corr[9][2] = {{4, 17}, {15, 17}, {28, 17}, {40, 17}, {54, 17}, {28, 5}, {28, 29}, {28, 10}, {28, 25}};
        for (auto& c : corr) if (walkable(c[0], c[1])) waypoints.push_back(IVec{c[0], c[1]});
        for (const Room& r : rooms) {                // walkable tile closest to the room's middle (furniture can block the centre)
            int cx = (r.x0 + r.x1) / 2, cy = (r.y0 + r.y1) / 2, bd = 1 << 30; IVec best;
            for (int y = r.y0; y <= r.y1; ++y) for (int x = r.x0; x <= r.x1; ++x)
                if (grid[y][x] == '.') { int d = std::abs(x - cx) + std::abs(y - cy); if (d < bd) { bd = d; best = IVec{x, y}; } }
            roomTargets.push_back(best);
        }
    }

    bool nearWall(int x, int y) const {
        static const int dd[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (auto& d : dd) { int nx = x + d[0], ny = y + d[1]; if (nx < 0 || ny < 0 || nx >= W || ny >= H || grid[ny][nx] != '.') return true; }
        return false;
    }
    void buildTileGraph() {
        int n = 0; idTile.clear();
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { if (grid[y][x] == '.') { tileId[y][x] = n++; idTile.push_back(IVec{x, y}); } else tileId[y][x] = -1; }
        tiles.reset(n, false, /*withMatrix=*/false);                 // ~1500 vertices: a V x V matrix would waste 18 MB
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
            if (tileId[y][x] < 0) continue;
            double a = nearWall(x, y) ? 0.25 : 0.0;
            if (x + 1 < W && tileId[y][x + 1] >= 0) tiles.addEdge(tileId[y][x], tileId[y][x + 1], 1.0 + a + (nearWall(x + 1, y) ? 0.25 : 0.0));
            if (y + 1 < H && tileId[y + 1][x] >= 0) tiles.addEdge(tileId[y][x], tileId[y + 1][x], 1.0 + a + (nearWall(x, y + 1) ? 0.25 : 0.0));
        }
    }

    // Level validation with DFS: everything the player needs must lie in the same connected component as the start tile.
    bool validate() {
        DynArray<int> comp; int components = tiles.connectedComponents(comp);
        int startComp = comp[tileId[playerStart.y][playerStart.x]];
        int reachableKeys = 0, reachableClosets = 0;
        for (const KeyItem& k : keys) { int tx = static_cast<int>(k.x / TILE), ty = static_cast<int>(k.y / TILE); if (tileId[ty][tx] >= 0 && comp[tileId[ty][tx]] == startComp) ++reachableKeys; }
        for (const IVec& c : closets) { IVec s = closetStand(c); if (s.valid() && comp[tileId[s.y][s.x]] == startComp) ++reachableClosets; }
        IVec ex{exitTile.x, exitTile.y + 1};
        bool exitOk = tileId[ex.y][ex.x] >= 0 && comp[tileId[ex.y][ex.x]] == startComp;
        char buf[200];
        std::snprintf(buf, sizeof buf, "%zu tiles, %d component(s), keys %d/%d, closets %d/%zu, exit %s", idTile.size(), components, reachableKeys, TOTAL_KEYS, reachableClosets, closets.size(), exitOk ? "ok" : "BLOCKED");
        validation = buf;
        return reachableKeys == TOTAL_KEYS && exitOk && reachableClosets == static_cast<int>(closets.size());
    }

    // places graph: 8 rooms + 9 corridor junctions, edges weighted by Euclidean distance in pixels
    void buildPlaces() {
        placeTile.clear();
        for (std::size_t i = 0; i < rooms.size(); ++i) placeTile.push_back(roomTargets[i]);
        static const int corr[9][2] = {{4, 17}, {15, 17}, {28, 17}, {40, 17}, {54, 17}, {28, 5}, {28, 10}, {28, 25}, {28, 29}};
        for (auto& c : corr) placeTile.push_back(IVec{c[0], c[1]});
        places.reset(static_cast<int>(placeTile.size()), false, true);   // small graph: matrix + list both kept
        auto dist = [&](int a, int b) { Vec2 p = center(placeTile[a].x, placeTile[a].y), q = center(placeTile[b].x, placeTile[b].y); return std::hypot(p.x - q.x, p.y - q.y); };
        const int chain[][2] = {{8, 9}, {9, 10}, {10, 11}, {11, 12}, {13, 14}, {14, 10}, {10, 15}, {15, 16}};   // corridors
        for (auto& e : chain) places.addEdge(e[0], e[1], dist(e[0], e[1]));
        for (std::size_t i = 0; i < rooms.size(); ++i) {                 // each room's door opens onto the nearest horizontal-corridor junction
            double cx = (rooms[i].x0 + rooms[i].x1) / 2.0; int best = 8; double bd = 1e9;
            for (int v = 8; v <= 12; ++v) if (std::fabs(placeTile[v].x - cx) < bd) { bd = std::fabs(placeTile[v].x - cx); best = v; }
            places.addEdge(static_cast<int>(i), best, dist(static_cast<int>(i), best));
        }
    }

    void buildHierarchy() {
        GeneralTree::Node* root = hierarchy.setRoot("Hospital");
        GeneralTree::Node* north = hierarchy.addChild(root, "North Wing");
        GeneralTree::Node* south = hierarchy.addChild(root, "South Wing");
        GeneralTree::Node* corr = hierarchy.addChild(root, "Corridors");
        DynArray<GeneralTree::Node*> roomNode;
        for (std::size_t i = 0; i < rooms.size(); ++i) roomNode.push_back(hierarchy.addChild(rooms[i].top ? north : south, roomName(static_cast<int>(i)), static_cast<int>(i)));
        for (std::size_t c = 0; c < closets.size(); ++c) {
            int r = roomAt(closets[c].x * double(TILE) + 1, closets[c].y * double(TILE) + 1);
            hierarchy.addChild(r >= 0 ? roomNode[r] : corr, "closet " + std::to_string(closets[c].x) + "," + std::to_string(closets[c].y), 1000 + static_cast<int>(c));
        }
        for (std::size_t k = 0; k < keys.size(); ++k) {
            int r = roomAt(keys[k].x, keys[k].y);
            if (r >= 0) hierarchy.addChild(roomNode[r], "key", 2000 + static_cast<int>(k));
        }
    }

    // Convert (start, goal) tiles into a vertex path. A start tile that is not walkable (monster hugging a corner)
    // is moved to the nearest walkable neighbour first.
    DynArray<Vec2> route(IVec start, IVec goal, bool weighted) const {
        DynArray<Vec2> out;
        if (start == goal) return out;
        auto fix = [&](IVec t) {
            if (t.x >= 0 && t.y >= 0 && t.x < W && t.y < H && tileId[t.y][t.x] >= 0) return t;
            for (int r = 1; r <= 2; ++r) for (int dy = -r; dy <= r; ++dy) for (int dx = -r; dx <= r; ++dx)
                if (walkable(t.x + dx, t.y + dy)) return IVec{t.x + dx, t.y + dy};
            return IVec{};
        };
        IVec s = fix(start);
        if (!s.valid() || goal.x < 0 || goal.y < 0 || goal.x >= W || goal.y >= H || tileId[goal.y][goal.x] < 0) return out;
        int src = tileId[s.y][s.x], dst = tileId[goal.y][goal.x];
        if (src == dst) return out;
        DynArray<int> pred;
        if (weighted) { DynArray<double> d; tiles.dijkstra(src, d, pred, dst); }
        else { DynArray<int> d; tiles.bfs(src, d, pred, dst); }
        DynArray<int> path = Graph::reportPath(pred, src, dst);
        for (std::size_t i = 1; i < path.size(); ++i) { IVec t = idTile[path[i]]; out.push_back(center(t.x, t.y)); }
        return out;
    }
};

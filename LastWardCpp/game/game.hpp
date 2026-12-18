// game.hpp - game rules: Player, Monster AI, Game loop (no graphics, no audio devices: fully testable headless).
//
// DSA used here (Lecture numbers in brackets)
//   Decision tree (15)         : the monster's top-level behaviour choice each frame
//   Expression trees (15)      : speed/aggression formulas are parsed from text once and evaluated every frame
//   Queue (8,9)                : patrol plan (LinkedQueue of predicted rooms), path (LinkedQueue of waypoints),
//                                sound events (CircularQueue between game logic and audio)
//   Deque (9)                  : the monster's memory of the last 4 rooms it walked through (sliding window)
//   Priority queue (10,16)     : closet-search order, best candidate first
//   Linked lists (7,8)         : key inventory, event log (newest first)
//   Graphs (18-22)             : see level.hpp; here also a DAG of objectives sorted topologically
//   Stack (4)                  : balanced-bracket check of every formula (inside ExprTree::parse)
#pragma once
#include <memory>
#include "brain.hpp"
#include "level.hpp"

enum class State { Title, Play, Dead, Win };
enum class MState { Patrol, Chase, Search };
enum class Act { Continue, StartChase, BeginSearch, KeepChasing, GiveUp };

struct Input { double dx = 0, dy = 0, aim = 0; bool hidePressed = false; };
struct Stain { double x, y; int kind; };
struct Ripple { double x, y, age; };

struct Player {
    double x = 0, y = 0, vx = 0, vy = 0;
    double walk = 0, lookMove = 0, look = 0, angle = 0;
    bool hidden = false, moving = false;
    IVec closet;
    double stepT = 0;
    Face face = Face::Right;
};

struct MonsterCtx { bool hidden; bool chasing; double dist; double lostT; };

class Game;

class Monster {
public:
    double x = 0, y = 0, angle = kPI;
    MState state = MState::Patrol;
    LinkedQueue<Vec2> path;                 // waypoints still to walk (a queue: first in, first out)
    LinkedQueue<int> patrolPlan;            // rooms it intends to visit next, predicted from your habits
    Deque<int> ctx{4};                      // rooms the monster itself walked through (most recent last)
    double pause = 1.0, repath = 0, lostT = 0, searchT = 0, dripT = 1.0, growlT = 4.0, thudT = 0.5;
    bool moved = false;
    double anim = 0;
    Face face = Face::Down;
    int planRoom = -1; std::string planWhy = "nothing yet";
    DynArray<IVec> searchList; std::size_t searchI = 0; IVec searchTarget; double checkT = -1; bool checking = false;
    std::string chaseWhy = "-", routePreview = "-";
    const char* decision = "-";            // label of the decision-tree leaf chosen last frame

    void init(Level& lv, Rng& rng) {                // also used to reset the monster for a new run
        Vec2 c = Level::center(lv.monsterStart.x, lv.monsterStart.y); x = c.x; y = c.y; angle = kPI;
        state = MState::Patrol; path.clear(); patrolPlan.clear(); ctx.clear();
        pause = 1.0; repath = lostT = searchT = 0; dripT = 1.0; thudT = 0.5; growlT = rng.uniform(3, 6);
        moved = false; anim = 0; face = Face::Down; planRoom = -1; planWhy = "nothing yet";
        searchList.clear(); searchI = 0; searchTarget = IVec(); checkT = -1; checking = false;
        chaseWhy = "-"; routePreview = "-"; decision = "-";
    }
    IVec tile() const { return IVec{static_cast<int>(std::floor(x / TILE)), static_cast<int>(std::floor(y / TILE))}; }
    void update(double dt, Game& g);

private:
    void setPath(const DynArray<Vec2>& p) { path.clear(); for (const Vec2& v : p) path.enqueue(v); }
    void beginPatrol(Game& g, double pause);
    void onArrive(Game& g);
    void pickPatrolTarget(Game& g);
    void refillPlan(Game& g);
    void beginSearch(Game& g);
    void nextCloset(Game& g);
    IVec interceptTarget(Game& g, double speed);
    bool canBeatPlayerTo(Game& g, int room);
    void faceToward(double dx, double dy, double k = 0.15) { if (std::fabs(dx) + std::fabs(dy) > 0.01) angle = angleLerp(angle, std::atan2(dy, dx), k); }
    bool follow(double dt, double speed);
    void startChase(Game& g);
};

class Game {
public:
    Rng rng;
    State state = State::Title;
    std::unique_ptr<Level> level;
    Player player;
    Monster monster;
    RouteBrain brain;
    CircularQueue<SoundEvent> sounds{256};  // audio layer drains this every frame
    LinkedList<int> inventory;              // indices of the keys collected, in order
    LinkedList<std::string> eventLog;       // newest first, at most 8 lines
    DynArray<Stain> stains;
    DynArray<Ripple> ripples;
    DecisionTree<MonsterCtx, Act> tree;
    std::string msg, deathText;
    double msgT = 0, shake = 0, danger = 0, flicker = 0, heartT = 1.0, tPlay = 0, deadT = 0, winT = 0, musicVolume = 0.35;
    int curRoom = -1; double roomT = 0;
    bool showBrain = false;
    // objectives as a directed acyclic graph: Wake up -> Key 1..4 -> Unlock exit -> Escape
    Graph objectives{7, true};
    DynArray<int> objectiveOrder;
    static const char* objectiveName(int v) { static const char* n[] = {"Wake up", "Key 1", "Key 2", "Key 3", "Key 4", "Unlock exit", "Escape"}; return n[v]; }

    explicit Game(const std::string& savePath, unsigned seed = std::random_device{}())
        : rng(seed), brain(savePath, &rng),
          fPatrol("62 * aggr"), fChase("(122 + 7 * keys) * aggr"), fSearch("122 * 0.7 * aggr"),
          fSkill("0.85 + 0.45 * skill"), fRamp("1 + 0.001 * t") {
        buildDecisionTree();
        for (int k = 1; k <= 4; ++k) { objectives.addEdge(0, k); objectives.addEdge(k, 5); }
        objectives.addEdge(5, 6);
        objectives.topologicalSort(objectiveOrder);
        resetRun(false);
    }

    int keysGot() const { return static_cast<int>(inventory.getLength()); }

    void resetRun(bool newRun = true) {
        level.reset(new Level(rng));
        player = Player();
        Vec2 c = Level::center(level->playerStart.x, level->playerStart.y); player.x = c.x; player.y = c.y;
        monster.init(*level, rng);
        if (newRun) brain.newRun();
        curRoom = -1; roomT = 0; inventory.clear(); stains.clear(); ripples.clear(); msg.clear(); msgT = 0;
        shake = danger = flicker = 0; heartT = 1.0; deadT = winT = tPlay = 0; deathText.clear();
        while (!sounds.isEmpty()) sounds.dequeue();
    }
    void startRun() {
        resetRun(true);
        state = State::Play;
        say("Find 4 keys.  Reach the EXIT.  Press H next to a closet to hide.", 5.0);
    }

    // ------- tuning formulas (expression trees): variables are refreshed before each evaluation
    double aggression() {
        double s = brain.skill();
        vars.set("skill", s < 0 ? 0 : s);
        double learned = s < 0 ? 1.0 : fSkill.evaluate(vars);
        vars.set("t", tPlay);
        return learned * std::min(1.10, fRamp.evaluate(vars));
    }
    double patrolSpeed() { vars.set("aggr", aggression()); return fPatrol.evaluate(vars); }
    double chaseSpeed() { vars.set("aggr", aggression()); vars.set("keys", keysGot()); return std::min(MONSTER_MAX_SPEED, fChase.evaluate(vars)); }
    double searchSpeed() { vars.set("aggr", aggression()); return std::min(MONSTER_MAX_SPEED, fSearch.evaluate(vars)); }
    const ExprTree& formulaChase() const { return fChase; }
    const ExprTree& formulaSkill() const { return fSkill; }
    const DecisionTree<MonsterCtx, Act>& decisionTree() const { return tree; }

    // ------- events out
    void say(const std::string& s, double secs = 2.5) {
        msg = s; msgT = secs;
        eventLog.insertFront(s);
        while (eventLog.getLength() > 8) eventLog.removeEnd();
    }
    void sound(int id, double vol = 1.0) { if (!sounds.isFull()) sounds.enqueue(SoundEvent{id, vol, 0, 0, 0, false}); }
    void soundAt(int id, double sx, double sy, double maxd, double vol = 1.0) { if (!sounds.isFull()) sounds.enqueue(SoundEvent{id, vol, sx, sy, maxd, true}); }

    void kill(const std::string& why) {
        if (state != State::Play) return;
        state = State::Dead;
        brain.recordRun(std::min(tPlay, 240.0) / 240.0, tPlay);
        brain.recordFinish(tPlay, false);
        deadT = 0; deathText = why;
        sound(SND_STINGER, 1.0); sound(SND_GROWL, 1.0);
    }
    void win() {
        state = State::Win; winT = 0;
        brain.recordRun(1.0, tPlay); brain.recordFinish(tPlay, true);
        sound(SND_WIN, 0.9);
    }

    void toggleHide() {
        Player& p = player; Monster& m = monster;
        if (p.hidden) { p.hidden = false; p.closet = IVec(); sound(SND_CREAK, 0.6); say("You climb out...", 1.5); return; }
        int ci = level->nearestCloset(p.x, p.y);
        if (ci < 0) { say("No closet nearby.", 1.2); return; }
        double d = std::hypot(m.x - p.x, m.y - p.y);
        if ((d < 7 * TILE && level->los(m.x, m.y, p.x, p.y)) || (m.state == MState::Chase && d < 2.5 * TILE)) { say("It's WATCHING you - you can't hide!", 2.0); return; }
        p.hidden = true; p.closet = level->closets[ci];
        brain.recordHide(closetKey(p.closet));
        sound(SND_CREAK, 0.8); say("Hiding...  stay quiet.  [H] to leave", 3.0);
    }
    static int closetKey(IVec c) { return c.y * Level::W + c.x; }

    // ------- one frame
    void update(double dt, const Input& in) {
        if (state == State::Dead) { deadT += dt; return; }
        if (state == State::Win) { winT += dt; return; }
        if (state != State::Play) return;
        Player& p = player; Level& lv = *level; Monster& m = monster;
        tPlay += dt;
        if (in.hidePressed) toggleHide();
        p.angle = in.aim; p.moving = false;
        double ox = p.x, oy = p.y;
        if (!p.hidden && (in.dx != 0 || in.dy != 0)) {
            double n = std::hypot(in.dx, in.dy);
            Vec2 np = lv.move(p.x, p.y, in.dx / n * PLAYER_SPEED * dt, in.dy / n * PLAYER_SPEED * dt, PLAYER_R);
            p.x = np.x; p.y = np.y; p.moving = true; p.lookMove = std::atan2(in.dy, in.dx);
            p.stepT -= dt;
            if (p.stepT <= 0) { sound(SND_STEP, 0.29); p.stepT = 0.36; }
        }
        p.walk += std::hypot(p.x - ox, p.y - oy) / PLAYER_STRIDE;                 // the walk cycle advances with real distance
        p.look = p.moving ? p.lookMove : p.angle;                                 // face where you walk; face the torch when standing
        double nvx = dt > 0 ? (p.x - ox) / dt : 0, nvy = dt > 0 ? (p.y - oy) / dt : 0;
        p.vx += (nvx - p.vx) * std::min(1.0, dt * 8); p.vy += (nvy - p.vy) * std::min(1.0, dt * 8);
        p.face = facingOf(p.look, &p.face);

        int r = lv.roomAt(p.x, p.y);                                              // the monster studies which rooms you visit
        if (r != curRoom) { curRoom = r; roomT = 0; }
        else if (r >= 0) { roomT += dt; if (roomT >= 0.5) brain.record(r); }

        m.update(dt, *this);
        if (state != State::Play) return;
        m.face = facingOf(m.angle, &m.face);
        double d = std::hypot(p.x - m.x, p.y - m.y);
        if (!p.hidden && d < 30) { kill("It caught you in the " + lv.locationText(p.x, p.y) + "."); return; }

        for (std::size_t i = 0; i < lv.keys.size(); ++i) {                        // keys
            KeyItem& k = lv.keys[i];
            if (!k.got && std::hypot(k.x - p.x, k.y - p.y) < 26) {
                k.got = true; inventory.insertEnd(static_cast<int>(i)); sound(SND_CHIME, 0.8);
                say("Key found!  (" + std::to_string(keysGot()) + "/" + std::to_string(TOTAL_KEYS) + ")  - something stirs...", 3.0);
                if (keysGot() == TOTAL_KEYS) say("All keys!  Get to the EXIT at the top of the long corridor!", 4.0);
            }
        }
        Vec2 ex = Level::center(lv.exitTile.x, lv.exitTile.y);
        if (std::hypot(ex.x - p.x, ex.y - p.y) < 50 && !p.hidden) {
            if (keysGot() >= TOTAL_KEYS) { win(); return; }
            say("Locked.  You need " + std::to_string(TOTAL_KEYS - keysGot()) + " more key(s).", 1.5);
        }

        double dg = clampd(1 - d / (14 * TILE), 0, 1);                            // danger -> heartbeat, music volume
        if (m.state == MState::Chase) dg = std::max(dg, 0.65);
        else if (m.state == MState::Search && d < 6 * TILE) dg = std::max(dg, 0.5);
        danger = dg;
        if (dg > 0.05) { heartT -= dt; if (heartT <= 0) { sound(SND_HEART, 0.3 + 0.7 * dg); heartT = 1.15 - 0.7 * dg; } }
        musicVolume = 0.3 + 0.35 * dg;
        if (flicker > 0) flicker -= dt; else if (rng.rand01() < 0.002 + 0.03 * dg * dg) flicker = rng.uniform(0.05, 0.2);
        shake = std::max(0.0, shake - dt);
        if (msgT > 0) msgT -= dt;
        for (Ripple& rp : ripples) rp.age += dt;
        DynArray<Ripple> keep; for (const Ripple& rp : ripples) if (rp.age < 0.7) keep.push_back(rp); ripples = keep;
    }

    // objectives: which vertices are done right now?
    bool objectiveDone(int v) const {
        if (v == 0) return true;
        if (v >= 1 && v <= 4) return keysGot() >= v;
        if (v == 5) return keysGot() >= TOTAL_KEYS;
        return state == State::Win;
    }

private:
    friend class Monster;
    Vars vars;
    ExprTree fPatrol, fChase, fSearch, fSkill, fRamp;

    void buildDecisionTree() {
        using T = DecisionTree<MonsterCtx, Act>;
        T::Node* beginSearch = tree.decision("begin searching closets", Act::BeginSearch);
        T::Node* cont1 = tree.decision("carry on (hidden player, not chasing)", Act::Continue);
        T::Node* keep1 = tree.decision("keep chasing (player in range)", Act::KeepChasing);
        T::Node* start = tree.decision("start chase!", Act::StartChase);
        T::Node* giveUp = tree.decision("lost you: back to patrol", Act::GiveUp);
        T::Node* keep2 = tree.decision("keep chasing (just out of range)", Act::KeepChasing);
        T::Node* cont2 = tree.decision("carry on patrolling/searching", Act::Continue);
        T::Node* qHiddenChasing = tree.question("monster chasing?", [](const MonsterCtx& c) { return c.chasing; }, beginSearch, cont1);
        T::Node* qAlready = tree.question("already chasing?", [](const MonsterCtx& c) { return c.chasing; }, keep1, start);
        T::Node* qLost = tree.question("lost for > 3 s?", [](const MonsterCtx& c) { return c.lostT > 3.0; }, giveUp, keep2);
        T::Node* qFarChasing = tree.question("monster chasing?", [](const MonsterCtx& c) { return c.chasing; }, qLost, cont2);
        T::Node* qNear = tree.question("player within 10 m?", [](const MonsterCtx& c) { return c.dist < CHASE_DIST; }, qAlready, qFarChasing);
        tree.setRoot(tree.question("player hidden?", [](const MonsterCtx& c) { return c.hidden; }, qHiddenChasing, qNear));
    }
};

// =====================================================================================================
//  Monster behaviour
// =====================================================================================================
inline bool Monster::follow(double dt, double speed) {
    if (path.isEmpty()) return true;
    Vec2 t = path.peek();
    double dx = t.x - x, dy = t.y - y, d = std::hypot(dx, dy), step = speed * dt;
    if (d <= step) { x = t.x; y = t.y; path.dequeue(); }
    else { x += dx / d * step; y += dy / d * step; }
    faceToward(dx, dy);
    moved = true;
    return path.isEmpty();
}

inline void Monster::beginPatrol(Game& g, double p) {        // back to patrolling: continue from where the player was heading
    state = MState::Patrol; path.clear(); patrolPlan.clear(); pause = p;
    ctx.clear(); DynArray<int> last = g.brain.lastRooms(2); for (int r : last) ctx.insertRear(r);
}

inline void Monster::onArrive(Game& g) {
    int r = g.level->roomAt(x, y);
    if (r >= 0 && (ctx.isEmpty() || ctx.peekRear() != r)) ctx.pushRearSliding(r);
}

// Predict up to three rooms ahead by feeding each prediction back in as if the player had gone there.
inline void Monster::refillPlan(Game& g) {
    DynArray<int> sim; for (std::size_t i = 0; i < ctx.size(); ++i) sim.push_back(ctx.at(i));
    for (int step = 0; step < 3; ++step) {
        double conf = 0; int r = g.brain.predict(sim, conf);
        if (r < 0) break;
        patrolPlan.enqueue(r); sim.push_back(r);
        if (step == 0) { char b[64]; std::snprintf(b, sizeof b, "learned route (%.0f%% sure)", conf * 100); planWhy = b; }
    }
}

inline void Monster::pickPatrolTarget(Game& g) {
    Level& lv = *g.level; RouteBrain& brain = g.brain;
    int here = lv.roomAt(x, y), room = -1; std::string why = "random wandering";
    if (g.rng.rand01() >= ROUTE_EXPLORE) {
        if (patrolPlan.isEmpty()) refillPlan(g);
        if (!patrolPlan.isEmpty()) { room = patrolPlan.dequeue(); why = planWhy; }
        else if (ctx.isEmpty()) { int s = brain.startRoom(); if (s >= 0) { room = s; why = "where you usually start"; } }
        if (room < 0) { int last = brain.lastRoom(); if (last >= 0 && last != here && (ctx.isEmpty() || last != ctx.peekRear())) { room = last; why = "your latest room"; } }
    } else patrolPlan.clear();                                // exploring: forget the plan
    DynArray<Vec2> p;
    if (room >= 0 && lv.roomTargets[room].valid()) {
        if (tile() == lv.roomTargets[room]) {                 // already standing there: count it, move on
            onArrive(g); planRoom = room; planWhy = "already there"; pause = 0.4; return;
        }
        p = lv.bfsPath(tile(), lv.roomTargets[room]);
    }
    if (p.empty()) {
        room = -1; why = "random wandering";
        IVec wp = lv.waypoints[g.rng.randint(0, static_cast<int>(lv.waypoints.size()) - 1)];
        p = lv.bfsPath(tile(), wp);
    }
    setPath(p); planRoom = room; planWhy = why; pause = g.rng.uniform(1.0, 2.5);
}

// You vanished into a closet: check the closets near where it lost you, the ones you have hidden in before FIRST.
inline void Monster::beginSearch(Game& g) {
    Player& p = *&g.player; Level& lv = *g.level;
    state = MState::Search; searchT = 0; checking = false; checkT = -1; path.clear();
    struct Cand { double score; IVec c; };
    struct BestFirst { bool operator()(const Cand& a, const Cand& b) const { return a.score > b.score; } };
    PriorityQueue<Cand, BestFirst> pq;                         // highest score comes out first
    for (const IVec& c : lv.closets) {
        Vec2 cc = Level::center(c.x, c.y); double dist = std::hypot(cc.x - p.x, cc.y - p.y);
        if (dist <= 9 * TILE && lv.closetStand(c).valid()) pq.insert(Cand{2.0 * g.brain.hideShare(Game::closetKey(c)) + (1.0 - dist / (9 * TILE)), c});
    }
    searchList.clear(); searchI = 0;
    std::size_t take = g.aggression() >= 1.0 ? 4 : 3;
    while (!pq.empty() && searchList.size() < take) searchList.push_back(pq.removeMin().c);
    nextCloset(g);
}

inline void Monster::nextCloset(Game& g) {
    Level& lv = *g.level;
    while (searchI < searchList.size()) {
        IVec c = searchList[searchI], stand = lv.closetStand(c);
        DynArray<Vec2> p = stand.valid() ? lv.bfsPath(tile(), stand) : DynArray<Vec2>();
        if (!p.empty() || tile() == stand) { searchTarget = c; setPath(p); checkT = -1; checking = false; return; }
        ++searchI;
    }
    searchTarget = IVec();
}

// Can the monster reach `room` before the player does? Dijkstra on the small "places" graph, once from each of them.
inline bool Monster::canBeatPlayerTo(Game& g, int room) {
    Level& lv = *g.level;
    DynArray<double> dm, dp; DynArray<int> pm, pp;
    lv.places.dijkstra(lv.placeAt(x, y), dm, pm);
    lv.places.dijkstra(lv.placeAt(g.player.x, g.player.y), dp, pp);
    DynArray<int> route = Graph::reportPath(pm, lv.placeAt(x, y), room);
    routePreview.clear();
    for (std::size_t i = 0; i < route.size(); ++i) { if (i) routePreview += " > "; routePreview += lv.placeName(route[i]); }
    return dm[room] <= dp[room] * 1.6 + 160;
}

// Where to run when it cannot see you: not where you ARE, but where you are going.
inline IVec Monster::interceptTarget(Game& g, double speed) {
    Player& p = g.player; Level& lv = *g.level;
    double d = std::hypot(p.x - x, p.y - y);
    IVec here{static_cast<int>(std::floor(p.x / TILE)), static_cast<int>(std::floor(p.y / TILE))};
    double sp = std::hypot(p.vx, p.vy);
    if (sp < 25 || d < 3 * TILE) { chaseWhy = "your position"; return here; }
    double T = clampd(d / (speed + sp), 0.0, 2.4), px = p.x, py = p.y;      // how far ahead of you it aims
    for (int i = 0; i < 12; ++i) {                                          // you keep running straight until a wall stops you
        double nx = px + p.vx * T / 12, ny = py + p.vy * T / 12;
        if (lv.blockedBox(nx, ny, PLAYER_R)) break;
        px = nx; py = ny;
    }
    IVec tile{static_cast<int>(std::floor(px / TILE)), static_cast<int>(std::floor(py / TILE))};
    char buf[96]; std::snprintf(buf, sizeof buf, "%.1fs ahead of you", T); std::string why = buf;
    if (!lv.walkable(tile.x, tile.y)) { tile = here; why = "your position"; }
    DynArray<int> hist = g.brain.lastRooms(2);
    if (!hist.empty()) {
        double conf = 0; int pr = g.brain.predict(hist, conf);              // learned: the room you usually go to next
        if (pr >= 0 && conf >= 0.5 && lv.roomAt(p.x, p.y) != pr && lv.roomTargets[pr].valid()) {
            Vec2 rc = Level::center(lv.roomTargets[pr].x, lv.roomTargets[pr].y);
            double dd = std::hypot(rc.x - p.x, rc.y - p.y);
            if (dd > 1 && (p.vx * (rc.x - p.x) + p.vy * (rc.y - p.y)) / (dd * sp) > 0.5 && dd < 14 * TILE && canBeatPlayerTo(g, pr)) {
                tile = lv.roomTargets[pr]; why = "your usual next room " + lv.roomName(pr) + " via " + routePreview;
            }
        }
    }
    chaseWhy = why;
    return tile;
}

inline void Monster::startChase(Game& g) {
    state = MState::Chase; path.clear(); repath = 0; lostT = 0;
    g.sound(SND_STINGER, 0.9);
    g.soundAt(SND_GROWL, x, y, 1400, 1.0);
    g.shake = std::max(g.shake, 0.6);
    g.say("IT SEES YOU!  RUN!", 2.0);
}

inline void Monster::update(double dt, Game& g) {
    Player& p = g.player; Level& lv = *g.level;
    double d = std::hypot(p.x - x, p.y - y);
    moved = false;
    double ox = x, oy = y;

    if (state == MState::Chase && !p.hidden) { if (d > LOSE_DIST) lostT += dt; else lostT = 0; }
    // ---- the decision tree picks what to do this frame
    DynArray<const char*> trail;
    Act act = g.tree.decide(MonsterCtx{p.hidden, state == MState::Chase, d, lostT}, &trail);
    decision = trail.back();
    bool skipBehaviour = false;
    switch (act) {
        case Act::StartChase: startChase(g); break;
        case Act::BeginSearch: beginSearch(g); skipBehaviour = true; break;
        case Act::GiveUp: beginPatrol(g, 1.0); skipBehaviour = true; break;
        default: break;
    }

    if (!skipBehaviour) {
        if (state == MState::Patrol) {
            if (path.isEmpty()) { pause -= dt; if (pause <= 0) pickPatrolTarget(g); }
            else if (follow(dt, g.patrolSpeed())) onArrive(g);
        } else if (state == MState::Chase) {
            double speed = g.chaseSpeed();
            if (lv.los(x, y, p.x, p.y) && d < 8 * TILE) {                    // sees you: run straight at you
                double dx = p.x - x, dy = p.y - y, n = std::max(std::hypot(dx, dy), 0.001);
                x += dx / n * speed * dt; y += dy / n * speed * dt;
                faceToward(dx, dy, 0.25); moved = true; path.clear();
                chaseWhy = "straight at you";
            } else {                                                          // lost sight: Dijkstra to where you are heading
                repath -= dt;
                if (repath <= 0 || path.isEmpty()) {
                    DynArray<Vec2> np = lv.dijkstraPath(tile(), interceptTarget(g, speed));
                    if (np.empty()) np = lv.dijkstraPath(tile(), IVec{static_cast<int>(std::floor(p.x / TILE)), static_cast<int>(std::floor(p.y / TILE))});
                    setPath(np); repath = 0.3;
                }
                follow(dt, speed);
            }
        } else {                                                              // Search
            if (searchTarget == IVec()) {                                     // nothing (left) to open: look around, then give up
                searchT += dt; angle += std::sin(searchT * 3.0) * dt * 2.5;
                if (searchT > 2.5) beginPatrol(g, 1.5);
            } else if (!path.isEmpty()) follow(dt, g.searchSpeed());
            else {                                                            // standing at a closet door
                Vec2 cc = Level::center(searchTarget.x, searchTarget.y);
                faceToward(cc.x - x, cc.y - y, 0.25);
                if (!checking) { checking = true; checkT = 1.6; g.soundAt(SND_CREAK, cc.x, cc.y, 900, 0.9); }
                checkT -= dt;
                if (checkT <= 0) {
                    if (p.hidden && p.closet == searchTarget) {
                        double share = g.brain.hideShare(Game::closetKey(searchTarget));
                        if (g.rng.rand01() < clampd((0.3 + 0.55 * share) * g.aggression(), 0.1, 0.95)) {
                            g.kill(share > 0.4 ? "It knew your favourite hiding place..." : "It tore the closet door open...");
                            return;
                        }
                    }
                    ++searchI; nextCloset(g);
                }
            }
        }
    }

    // ---- creepy ambience: blood, growls, footsteps
    bool chasing = state == MState::Chase;
    dripT -= dt;
    if (dripT <= 0) {
        double bx = x + std::cos(angle) * 22 + g.rng.uniform(-8, 8), by = y + std::sin(angle) * 22 + g.rng.uniform(-8, 8);
        g.stains.push_back(Stain{bx, by, g.rng.randint(0, 5)});
        if (g.stains.size() > 600) g.stains.eraseAt(0);
        g.ripples.push_back(Ripple{bx, by, 0});
        g.soundAt(SND_DRIP, bx, by, 620, 0.9);
        dripT = chasing ? g.rng.uniform(0.1, 0.28) : g.rng.uniform(0.3, 0.8);
    }
    growlT -= dt;
    if (growlT <= 0) { g.soundAt(SND_GROWL, x, y, 1000, 1.0); growlT = chasing ? g.rng.uniform(2.0, 4.0) : g.rng.uniform(5.0, 10.0); }
    if (moved) {
        thudT -= dt;
        if (thudT <= 0) { g.soundAt(SND_THUD, x, y, 800, 0.9); thudT = chasing ? 0.36 : 0.7; }
        anim += std::hypot(x - ox, y - oy) / MONSTER_STRIDE;                  // legs move with the distance actually covered
    }
}

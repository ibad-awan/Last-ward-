// THE LAST WARD  -  C++ / raylib front end.
// All game rules live in game/*.hpp (testable without a window); this file only draws, plays sound and reads the keyboard.
//
// Controls: WASD move | mouse aims the flashlight | H hide in / leave a closet | ESC title / quit
//           F3 monster brain | F4 make the monster forget | F5 data-structure panel
#include <cstdio>
#include <cstring>
#include <string>
#include "raylib.h"
#include "game/audio_synth.hpp"
#include "game/diagnostics.hpp"
#include "game/game.hpp"

// ------------------------------------------------------------------ small helpers
static const int W = 2560, H = 1600;
static inline Color rgba(int r, int g, int b, int a = 255) { return Color{(unsigned char)std::max(0, std::min(255, r)), (unsigned char)std::max(0, std::min(255, g)), (unsigned char)std::max(0, std::min(255, b)), (unsigned char)std::max(0, std::min(255, a))}; }
static inline unsigned hash2(int x, int y) { unsigned h = ((unsigned)x * 73856093u) ^ ((unsigned)y * 19349663u); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h; }
static void textCentered(const char* s, int cx, int y, int size, Color c, bool shadow = true) {
    int w = MeasureText(s, size);
    if (shadow) DrawText(s, cx - w / 2 + 2, y + 2, size, rgba(0, 0, 0, 200));
    DrawText(s, cx - w / 2, y, size, c);
}
static void panelBox(Rectangle r, int alpha = 170, Color edge = rgba(150, 26, 26, 210)) {
    DrawRectangleRounded(r, 0.12f, 6, rgba(0, 0, 0, alpha));
    DrawRectangleRoundedLines(r, 0.12f, 6, edge);
}
static void softCircle(float x, float y, float radius, Color c) {
    const int steps = 8;
    for (int i = steps; i >= 1; --i) {
        float r = radius * (float)i / steps;
        unsigned char a = (unsigned char)((float)c.a / steps);
        DrawCircle((int)x, (int)y, r, Color{c.r, c.g, c.b, a});
    }
}
static void glow(float x, float y, float radius, Color c) {                 // additive soft light
    BeginBlendMode(BLEND_ADDITIVE);
    softCircle(x, y, radius, c);
    EndBlendMode();
}

// ------------------------------------------------------------------ sprite sheets (same layout as the Python version)
struct Sheet {
    Texture2D tex{}; bool ok = false;
    int cols = 1; float cw = 0, ch = 0;
    int row[4] = {0, 0, 0, 0}, count[4] = {1, 1, 1, 1}; bool flip[4] = {false, false, false, false};   // indexed by Face
    float scale = 0.5f;
    float drawW() const { return cw * scale; }
    float drawH() const { return ch * scale; }
    static int seqLen(int n) { return n == 3 ? 4 : n; }                              // 3-frame cycles ping-pong: 0 1 2 1
    int frameIndex(Face f, double t) const {
        int n = count[(int)f], k = (int)std::floor(t); int len = seqLen(n); if (len <= 0) return 0;
        k = ((k % len) + len) % len;
        return n == 3 ? (k == 3 ? 1 : k) : k;
    }
    void draw(Face f, double t, float x, float feetY, float alpha, float feetOffset, Rectangle* outRect = nullptr) const {
        int fi = frameIndex(f, t); int fr = (int)f;
        Rectangle src{fi * cw, row[fr] * ch, flip[fr] ? -cw : cw, ch};
        Rectangle dst{std::floor(x - drawW() / 2), std::floor(feetY + feetOffset - drawH()), drawW(), drawH()};
        DrawTexturePro(tex, src, dst, Vector2{0, 0}, 0, Fade(WHITE, alpha));
        if (outRect) *outRect = dst;
    }
};

static std::string findAsset(const char* word) {
    std::string app = GetApplicationDirectory();
    std::string folders[5] = {"assets", app + "assets", app, ".", "../assets"};
    for (auto& f : folders) {
        std::string exact = f + "/" + word + ".png"; if (FileExists(exact.c_str())) return exact;
        if (!DirectoryExists(f.c_str())) continue;
        FilePathList list = LoadDirectoryFiles(f.c_str());
        std::string found;
        for (unsigned i = 0; i < list.count && found.empty(); ++i) {                     // forgiving: "survivor (1).png" etc.
            std::string p = list.paths[i]; std::string base = p.substr(p.find_last_of("/\\") + 1);
            for (auto& ch : base) ch = (char)std::tolower((unsigned char)ch);
            if (base.rfind(word, 0) == 0 && base.size() > 4 && base.substr(base.size() - 4) == ".png") found = p;
        }
        UnloadDirectoryFiles(list);
        if (!found.empty()) return found;
    }
    return "";
}

static bool loadSheet(Sheet& s, const char* word, int cols, int rows, double aspect, const char* kind, std::string& err) {
    std::string path = findAsset(word);
    if (path.empty()) { err = std::string("cannot find ") + word + ".png"; return false; }
    Image img = LoadImage(path.c_str());
    if (!img.data) { err = path + " could not be read"; return false; }
    double ratio = double(img.width) / img.height;
    if (std::fabs(ratio - aspect) / aspect > 0.08) {
        err = std::string(word) + ".png is " + std::to_string(img.width) + "x" + std::to_string(img.height) + " - that is the wrong sheet (is it a copy of the other character's file?)";
        UnloadImage(img); return false;
    }
    s.tex = LoadTextureFromImage(img); UnloadImage(img);
    SetTextureFilter(s.tex, TEXTURE_FILTER_BILINEAR);
    s.cols = cols; s.cw = float(s.tex.width) / cols; s.ch = float(s.tex.height) / rows;
    if (std::strcmp(kind, "survivor") == 0) {          // rows: down(3 frames) / up(4) / right(4); left = right mirrored
        int row[4] = {2, 0, 2, 1}, cnt[4] = {4, 3, 4, 4}; bool fl[4] = {false, false, true, false};
        for (int i = 0; i < 4; ++i) { s.row[i] = row[i]; s.count[i] = cnt[i]; s.flip[i] = fl[i]; }
    } else {                                           // monster rows: down / up / left (6 frames each); right = left mirrored
        int row[4] = {2, 0, 2, 1}; bool fl[4] = {true, false, false, false};
        for (int i = 0; i < 4; ++i) { s.row[i] = row[i]; s.count[i] = 6; s.flip[i] = fl[i]; }
    }
    s.ok = true; return true;
}

// where things are on the art (fractions of the sprite rectangle), indexed by Face {Right, Down, Left, Up}
static const float SURVIVOR_TORCH[4][2] = {{0.98f, 0.52f}, {0.16f, 0.66f}, {0.02f, 0.52f}, {0.80f, 0.30f}};
struct EyePts { int n; float p[2][2]; };
static const EyePts MONSTER_EYES[4] = {{1, {{0.73f, 0.115f}}}, {2, {{0.43f, 0.105f}, {0.57f, 0.105f}}}, {1, {{0.27f, 0.115f}}}, {0, {}}};
constexpr float SURVIVOR_FEET = 16, MONSTER_FEET = 28, LIGHT_DY = -10, TURN_FADE = 0.14f;

struct PoseFade { bool has = false; Face face = Face::Down; double frameT = 0; float fade = 0; Face oldFace = Face::Down; double oldT = 0; };

// ------------------------------------------------------------------ audio
struct Voice { Sound src{}; Sound alias[5]{}; int next = 0; bool ok = false; };
struct AudioBank {
    bool enabled = false;
    Voice voice[11];                    // SoundId 0..8, plus two extra footstep variants (9, 10)
    Music menu{}, gameMusic{}; bool hasMenu = false, hasGame = false;
    Sound drone{}; bool hasDrone = false;
    int track = 0;                      // 0 none, 1 menu, 2 game
    int stepIdx = 0;

    static Sound make(const synth::Samples& s, double spread) {
        DynArray<std::int16_t> pcm = synth::toStereo16(s, spread);
        Wave w{}; w.frameCount = (unsigned)(pcm.size() / 2); w.sampleRate = synth::SR; w.sampleSize = 16; w.channels = 2;
        w.data = MemAlloc((unsigned)(pcm.size() * sizeof(std::int16_t))); std::memcpy(w.data, pcm.begin(), pcm.size() * sizeof(std::int16_t));
        Sound snd = LoadSoundFromWave(w); MemFree(w.data); return snd;
    }
    void addVoice(int slot, const synth::Samples& s, double spread) {
        Voice& v = voice[slot]; v.src = make(s, spread); for (auto& a : v.alias) a = LoadSoundAlias(v.src); v.ok = true;
    }
    static bool findMusic(const char* base, std::string& out) {
        std::string app = GetApplicationDirectory();
        for (const char* ext : {".mp3", ".wav", ".ogg"}) for (std::string dir : {std::string("."), app, std::string("assets")}) {
            std::string p = dir + "/" + base + ext; if (FileExists(p.c_str())) { out = p; return true; }
        }
        return false;
    }
    void init(Rng& rng) {
        InitAudioDevice(); enabled = IsAudioDeviceReady(); if (!enabled) { std::printf("[AUDIO] no audio device - the game will be silent\n"); return; }
        addVoice(SND_GROWL, synth::growl(), 0.008); addVoice(SND_DRIP, synth::drip(rng), 0.012); addVoice(SND_HEART, synth::heartbeat(), 0.0);
        addVoice(SND_STINGER, synth::stinger(), 0.015); addVoice(SND_THUD, synth::thud(), 0.006);
        addVoice(SND_STEP, synth::step(11), 0.002); addVoice(9, synth::step(23), 0.002); addVoice(10, synth::step(37), 0.002);
        addVoice(SND_CHIME, synth::chime(), 0.01); addVoice(SND_CREAK, synth::creak(), 0.008); addVoice(SND_WIN, synth::win(), 0.015);
        std::string p;
        if (findMusic("menu_music", p)) { menu = LoadMusicStream(p.c_str()); hasMenu = true; menu.looping = true; std::printf("[AUDIO] menu music: %s\n", p.c_str()); } else std::printf("[AUDIO] menu_music.mp3 not found - using the built-in drone\n");
        if (findMusic("game_music", p)) { gameMusic = LoadMusicStream(p.c_str()); hasGame = true; gameMusic.looping = true; std::printf("[AUDIO] game music: %s\n", p.c_str()); } else std::printf("[AUDIO] game_music.mp3 not found - using the built-in drone\n");
        if (!hasMenu || !hasGame) { drone = make(synth::drone(), 0.0); hasDrone = true; }
    }
    void playMusic(int which, float vol) {
        if (!enabled) return;
        bool has = which == 1 ? hasMenu : hasGame; Music& m = which == 1 ? menu : gameMusic;
        if (track != which) {
            if (track == 1 && hasMenu) StopMusicStream(menu); if (track == 2 && hasGame) StopMusicStream(gameMusic); if (hasDrone) StopSound(drone);
            track = which; if (has) PlayMusicStream(m);
        }
        if (has) SetMusicVolume(m, vol); else if (hasDrone) { SetSoundVolume(drone, vol); if (!IsSoundPlaying(drone)) PlaySound(drone); }
    }
    void setVolume(float vol) { if (!enabled) return; if (track == 2 && hasGame) SetMusicVolume(gameMusic, vol); else if (track == 2 && hasDrone) SetSoundVolume(drone, vol); }
    void update() { if (!enabled) return; if (hasMenu && track == 1) UpdateMusicStream(menu); if (hasGame && track == 2) UpdateMusicStream(gameMusic); }
    void stopMusic() { if (!enabled) return; if (track == 1 && hasMenu) StopMusicStream(menu); if (track == 2 && hasGame) StopMusicStream(gameMusic); if (hasDrone) StopSound(drone); track = 0; }
    void play(const SoundEvent& e, double lx, double ly) {
        if (!enabled) return;
        int slot = e.id; if (e.id == SND_STEP) { int k = stepIdx++ % 3; slot = k == 0 ? SND_STEP : 8 + k; }
        Voice& v = voice[slot]; if (!v.ok) return;
        double vol = e.vol, pan = 0;
        if (e.positional) {
            double d = std::hypot(e.x - lx, e.y - ly); if (d >= e.maxd) return;
            vol = std::pow(1 - d / e.maxd, 1.5) * e.vol; pan = clampd((e.x - lx) / 400.0, -1, 1);
        }
        Sound& a = v.alias[v.next]; v.next = (v.next + 1) % 5;
        SetSoundVolume(a, (float)clampd(vol, 0, 1)); SetSoundPan(a, (float)(0.5 - 0.375 * pan)); PlaySound(a);    // raylib pan: 0 = right, 1 = left
    }
};

// ------------------------------------------------------------------ renderer
struct Lamp { float x, y; int kind; };                 // kind: 0 dead, 1 steady, 2 flickering
struct Dust { float x, y, vx, vy; };

struct App {
    Game game; AudioBank audio;
    Sheet survivor, monsterSheet; std::string spriteError;
    RenderTexture2D levelRT{}, lightRT{}; Texture2D vignette{}, vignetteRed{};
    PoseFade playerFade, monsterFade;
    DynArray<Lamp> lamps; DynArray<Dust> dust;
    double time = 0; Level* bakedFor = nullptr;
    bool showDsa = false; DynArray<std::string> benchLines; bool benchDone = false;
    DynArray<std::string> dsaCache; double dsaAt = -1;
    Rectangle playerRect{}, monsterRect{}; bool haveMonsterRect = false;
    Rng fxRng{99};
    bool mouseHidden = false;

    explicit App(const std::string& save) : game(save) {}
};

static Vector2 camOf(App& a) {
    double sh = a.game.shake * 8;
    return Vector2{(float)(a.game.player.x + a.fxRng.uniform(-sh, sh)), (float)(a.game.player.y + a.fxRng.uniform(-sh, sh))};
}

// Pre-render the whole hospital into one texture: floors, walls with a 3-D front face, shadows, furniture.
static void bakeLevel(App& a) {
    Level& lv = *a.game.level;
    BeginTextureMode(a.levelRT);
    ClearBackground(rgba(6, 6, 8));
    for (int y = 0; y < Level::H; ++y) for (int x = 0; x < Level::W; ++x) {
        char c = lv.grid[y][x]; int px = x * TILE, py = y * TILE; unsigned h = hash2(x, y);
        int room = lv.roomAt(px + TILE / 2, py + TILE / 2);
        if (c == '#') {
            bool floorBelow = y + 1 < Level::H && lv.grid[y + 1][x] != '#';
            DrawRectangle(px, py, TILE, TILE, rgba(26, 30, 32));
            if (floorBelow) { DrawRectangle(px, py + TILE - 16, TILE, 16, rgba(58, 68, 66)); DrawRectangle(px, py + TILE - 16, TILE, 2, rgba(96, 108, 102)); DrawRectangle(px, py + TILE - 3, TILE, 3, rgba(20, 24, 24)); }
            continue;
        }
        int v = (int)(h % 7);
        Color base = room < 0 ? rgba(112 + v, 118 + v, 110 + v) : (lv.rooms[room].top ? rgba(100 + v, 118 + v, 116 + v) : rgba(116 + v, 108 + v, 100 + v));
        DrawRectangle(px, py, TILE, TILE, base);
        DrawRectangleLines(px, py, TILE, TILE, rgba(base.r - 22, base.g - 22, base.b - 22));
        if (h % 11 == 0) DrawRectangle(px + 6, py + 9, 10, 2, rgba(base.r - 14, base.g - 14, base.b - 14));
        if (y > 0 && lv.grid[y - 1][x] == '#') DrawRectangleGradientV(px, py, TILE, 14, rgba(0, 0, 0, 120), rgba(0, 0, 0, 0));      // shadow under the wall
        if (c == 'C') {                                                                                                          // closet
            DrawRectangle(px + 3, py + 2, TILE - 6, TILE - 4, rgba(70, 48, 30)); DrawRectangle(px + 3, py + 2, TILE - 6, 5, rgba(98, 70, 44));
            DrawLine(px + TILE / 2, py + 8, px + TILE / 2, py + TILE - 4, rgba(30, 20, 12)); DrawCircle(px + TILE / 2 - 4, py + TILE / 2, 2, rgba(190, 160, 80)); DrawCircle(px + TILE / 2 + 4, py + TILE / 2, 2, rgba(190, 160, 80));
        } else if (c == 'B') {                                                                                                   // hospital bed
            DrawRectangle(px + 3, py + 3, TILE - 6, TILE - 6, rgba(196, 202, 206)); DrawRectangle(px + 5, py + 5, TILE - 10, 11, rgba(236, 238, 240));
            DrawRectangle(px + 3, py + 20, TILE - 6, TILE - 23, rgba(88, 118, 136)); DrawRectangleLines(px + 3, py + 3, TILE - 6, TILE - 6, rgba(60, 66, 72));
        }
    }
    // closets are drawn on top of floor tiles; the exit door sits in the top wall
    EndTextureMode();
    a.lamps.clear();
    static const int lampTiles[][2] = {{8, 17}, {20, 17}, {36, 17}, {48, 17}, {28, 8}, {28, 22}, {28, 31}, {4, 17}, {56, 17}, {28, 4}};
    int idx = 0; for (auto& t : lampTiles) { Vec2 c = Level::center(t[0], t[1]); a.lamps.push_back(Lamp{(float)c.x, (float)c.y, (idx % 3 == 1) ? 2 : (idx % 5 == 4 ? 0 : 1)}); ++idx; }
    for (std::size_t i = 0; i < lv.rooms.size(); ++i) { Vec2 c = Level::center((lv.rooms[i].x0 + lv.rooms[i].x1) / 2, (lv.rooms[i].y0 + lv.rooms[i].y1) / 2); a.lamps.push_back(Lamp{(float)c.x, (float)c.y, (i % 3 == 0) ? 0 : ((i % 3 == 1) ? 2 : 1)}); }
    a.bakedFor = &lv;
}

static float lampLevel(const Lamp& L, double t) {
    if (L.kind == 0) return 0.0f;
    if (L.kind == 1) return 1.0f;
    double f = std::sin(t * 13.0 + L.x) * std::sin(t * 5.3 + L.y);
    return f > 0.55 ? 0.0f : (f > 0.2 ? 0.5f : 1.0f);
}

// light mask: drawn at half resolution into lightRT, then multiplied over the scene
static void buildLight(App& a, Vector2 cam) {
    Game& g = a.game; Player& p = g.player; Level& lv = *g.level;
    const int hw = W / 2, hh = H / 2;
    BeginTextureMode(a.lightRT);
    ClearBackground(rgba(9, 9, 12));
    BeginBlendMode(BLEND_ADDITIVE);
    float psx = (float)(p.x - cam.x + W / 2.0) / 2, psy = (float)(p.y - cam.y + H / 2.0 + LIGHT_DY) / 2;
    if (!p.hidden) softCircle(psx, psy, 34, rgba(255, 255, 255, 165));          // faint glow around you
    for (const Lamp& L : a.lamps) {
        float lvl = lampLevel(L, a.time); if (lvl <= 0) continue;
        float lx = (L.x - cam.x + W / 2.0f) / 2, ly = (L.y - cam.y + H / 2.0f) / 2;
        if (lx < -80 || lx > hw + 80 || ly < -80 || ly > hh + 80) continue;
        softCircle(lx, ly, 56, rgba(255, 238, 200, (int)(120 * lvl)));
    }
    if (!p.hidden) {
        // flashlight: rays are cast against the walls, then the beam is drawn as nested fans so brightness falls off with distance
        const int NRAY = 61; double ang = p.angle, half = 42.0 * kPI / 180.0; double ray[NRAY]; double ca[NRAY];
        for (int i = 0; i < NRAY; ++i) {
            double aa = ang - half + 2 * half * i / (NRAY - 1); ca[i] = aa; double d = 0;
            while (d < LIGHT_RANGE) { d += 8; if (lv.solidAt(p.x + std::cos(aa) * d, p.y + LIGHT_DY + std::sin(aa) * d)) { d += 6; break; } }
            ray[i] = std::min(d, LIGHT_RANGE + 6);
        }
        struct Zone { int i0, i1; double strength; } zones[3] = {{0, 60, 0.35}, {9, 51, 0.65}, {19, 41, 1.0}};
        const int LAYERS = 10; bool lit = g.flicker <= 0;
        for (int zi = 0; zi < 3; ++zi) {
            if (zi > 0 && !lit) continue;                                  // the torch flickers: only the wide dim cone survives
            for (int j = 0; j < LAYERS; ++j) {
                double rj = LIGHT_RANGE * (1.0 - double(j) / LAYERS), rn = LIGHT_RANGE * (1.0 - double(j + 1) / LAYERS);
                auto target = [&](double r) { return std::pow(std::max(0.0, 1.0 - r / LIGHT_RANGE), 1.2) * 255.0 * zones[zi].strength * (zi == 0 ? 0.55 : 0.5); };
                double cum = target((rj + rn) / 2), prev = j == 0 ? 0 : target((rj + rn + (rj - rn) * 2) / 2);
                int alpha = (int)std::max(0.0, cum - prev) + (j == LAYERS - 1 ? 8 : 0); if (alpha <= 0) continue;
                Vector2 pts[NRAY + 2]; int n = 0; pts[n++] = Vector2{psx, psy};
                for (int i = zones[zi].i0; i <= zones[zi].i1; ++i) { double d = std::min(ray[i], rj); pts[n++] = Vector2{(float)(psx + std::cos(ca[i]) * d / 2), (float)(psy + std::sin(ca[i]) * d / 2)}; }
                DrawTriangleFan(pts, n, rgba(255, 244, 222, alpha));
            }
        }
    }
    EndBlendMode();
    EndTextureMode();
}

static void drawKeyIcon(float x, float y, float s, Color c) {
    DrawCircleLines((int)x - (int)(7 * s), (int)y, 5 * s, c); DrawCircle((int)x - (int)(7 * s), (int)y, 2 * s, c);
    DrawRectangle((int)(x - 3 * s), (int)(y - 1.5f * s), (int)(14 * s), (int)(3 * s), c);
    DrawRectangle((int)(x + 7 * s), (int)(y), (int)(2.5f * s), (int)(5 * s), c); DrawRectangle((int)(x + 3 * s), (int)(y), (int)(2.5f * s), (int)(4 * s), c);
}

static float ecgWave(float p) {
    if (p < 0.10f) return 0.12f * std::sin(p / 0.10f * (float)kPI);
    if (p < 0.16f) return 0;
    if (p < 0.18f) return -0.15f;
    if (p < 0.22f) return 1.0f * (1.0f - std::fabs((p - 0.20f) / 0.02f));
    if (p < 0.25f) return -0.25f;
    if (p < 0.40f) return 0;
    if (p < 0.55f) return 0.25f * std::sin((p - 0.40f) / 0.15f * (float)kPI);
    return 0;
}

// draws one actor with a quick dissolve when its facing changes instead of snapping to the new sprite
static void drawActor(const Sheet& sh, PoseFade& pf, Face face, double animT, float x, float feetY, float feetOffset, float dt, Rectangle& outRect) {
    if (pf.has && pf.face != face) { pf.oldFace = pf.face; pf.oldT = pf.frameT; pf.fade = TURN_FADE; }
    pf.has = true; pf.face = face; pf.frameT = animT;
    sh.draw(face, animT, x, feetY, 1.0f, feetOffset, &outRect);
    if (pf.fade > 0) { sh.draw(pf.oldFace, pf.oldT, x, feetY, pf.fade / TURN_FADE, feetOffset); pf.fade = std::max(0.0f, pf.fade - dt); }
}

static void drawWorld(App& a, Vector2 cam, float dt) {
    Game& g = a.game; Player& p = g.player; Monster& m = g.monster; Level& lv = *g.level;
    Camera2D c2{Vector2{W / 2.0f, H / 2.0f}, cam, 0, 1};
    ClearBackground(BLACK);
    BeginMode2D(c2);
    DrawTextureRec(a.levelRT.texture, Rectangle{0, 0, (float)a.levelRT.texture.width, -(float)a.levelRT.texture.height}, Vector2{0, 0}, WHITE);
    // exit door
    {
        Vec2 e = Level::center(lv.exitTile.x, lv.exitTile.y); bool open = g.keysGot() >= TOTAL_KEYS;
        DrawRectangle((int)e.x - 20, (int)e.y - 20, 40, 40, rgba(36, 40, 40)); DrawRectangle((int)e.x - 16, (int)e.y - 16, 32, 36, open ? rgba(40, 110, 60) : rgba(90, 30, 30));
        DrawText("EXIT", (int)e.x - 14, (int)e.y - 6, 12, open ? rgba(200, 255, 210) : rgba(230, 160, 150));
    }
    for (const Stain& s : g.stains) { float sz = 5.0f + (s.kind % 3) * 2.5f; DrawEllipse((int)s.x, (int)s.y, sz, sz * 0.7f, rgba(96 + s.kind * 3, 8, 8, 200)); }
    for (const Ripple& r : g.ripples) DrawCircleLines((int)r.x, (int)r.y, 2 + (float)r.age * 22, rgba(130, 12, 12, 200));
    for (const KeyItem& k : lv.keys) if (!k.got) {
        float bob = (float)std::sin(a.time * 3 + k.x) * 2.5f;
        DrawEllipse((int)k.x, (int)k.y + 12, 11, 3.5f, rgba(14, 14, 16, 200)); drawKeyIcon((float)k.x, (float)k.y + bob, 1.5f, rgba(236, 200, 70));
    }
    for (const Dust& d : a.dust) DrawRectangle((int)d.x, (int)d.y, 2, 2, rgba(190, 186, 170, 90));

    // actors, sorted by y so whoever is lower on the screen is drawn in front
    a.haveMonsterRect = false;
    auto drawMonster = [&]() {
        double jitter = m.state == MState::Chase ? a.fxRng.uniform(-1.5, 1.5) : 0;
        if (a.monsterSheet.ok) { drawActor(a.monsterSheet, a.monsterFade, m.face, m.anim, (float)(m.x + jitter), (float)m.y, MONSTER_FEET, dt, a.monsterRect); a.haveMonsterRect = true; }
        else {
            DrawEllipse((int)m.x, (int)m.y + 14, 16, 6, rgba(0, 0, 0, 140)); DrawCircle((int)m.x, (int)m.y, 17, rgba(30, 6, 6));
            DrawCircle((int)(m.x + std::cos(m.angle) * 12), (int)(m.y + std::sin(m.angle) * 12), 4, rgba(255, 70, 60));
        }
    };
    auto drawPlayer = [&]() {
        if (p.hidden) return;
        double animT = p.moving ? p.walk : 0.0;
        if (a.survivor.ok) drawActor(a.survivor, a.playerFade, p.face, animT, (float)p.x, (float)p.y + (p.moving ? 0.0f : (float)std::round(std::sin(a.time * 2.2) * 0.8)), SURVIVOR_FEET, dt, a.playerRect);
        else { DrawEllipse((int)p.x, (int)p.y + 12, 11, 4, rgba(0, 0, 0, 140)); DrawCircle((int)p.x, (int)p.y, 11, rgba(70, 100, 140)); DrawLine((int)p.x, (int)p.y, (int)(p.x + std::cos(p.angle) * 18), (int)(p.y + std::sin(p.angle) * 18), rgba(240, 230, 160)); a.playerRect = Rectangle{(float)p.x - 11, (float)p.y - 11, 22, 22}; }
    };
    if (m.y < p.y) { drawMonster(); drawPlayer(); } else { drawPlayer(); drawMonster(); }
    EndMode2D();

    // darkness: multiply the scene by the light mask
    buildLight(a, cam);
    BeginBlendMode(BLEND_MULTIPLIED);
    DrawTexturePro(a.lightRT.texture, Rectangle{0, 0, (float)a.lightRT.texture.width, -(float)a.lightRT.texture.height}, Rectangle{0, 0, (float)W, (float)H}, Vector2{0, 0}, 0, WHITE);
    EndBlendMode();

    // glows that must stay visible in the dark
    auto toScreen = [&](double wx, double wy) { return Vector2{(float)(wx - cam.x + W / 2.0), (float)(wy - cam.y + H / 2.0)}; };
    if (!p.hidden) {
        Vector2 tip;
        if (a.survivor.ok) tip = Vector2{a.playerRect.x - (float)cam.x + W / 2.0f + SURVIVOR_TORCH[(int)p.face][0] * a.playerRect.width, a.playerRect.y - (float)cam.y + H / 2.0f + SURVIVOR_TORCH[(int)p.face][1] * a.playerRect.height};
        else tip = toScreen(p.x + std::cos(p.angle) * 18, p.y + std::sin(p.angle) * 18);
        glow(tip.x, tip.y, 22, rgba(255, 230, 170, 150));
    }
    double dpm = std::hypot(m.x - p.x, m.y - p.y);
    if (dpm < 12 * TILE && lv.los(p.x, p.y, m.x, m.y)) {
        if (a.monsterSheet.ok && a.haveMonsterRect) {
            const EyePts& e = MONSTER_EYES[(int)m.face];
            for (int i = 0; i < e.n; ++i) { Vector2 q{a.monsterRect.x - (float)cam.x + W / 2.0f + e.p[i][0] * a.monsterRect.width, a.monsterRect.y - (float)cam.y + H / 2.0f + e.p[i][1] * a.monsterRect.height}; glow(q.x, q.y, 26, rgba(255, 50, 40, 170)); DrawCircle((int)q.x, (int)q.y, 2, rgba(255, 110, 100)); }
        } else { Vector2 q = toScreen(m.x + std::cos(m.angle) * 12, m.y + std::sin(m.angle) * 12); glow(q.x, q.y, 26, rgba(255, 50, 40, 170)); }
    }
    for (const KeyItem& k : lv.keys) if (!k.got && std::hypot(k.x - p.x, k.y - p.y) < 7 * TILE && lv.los(p.x, p.y, k.x, k.y)) {
        Vector2 q = toScreen(k.x, k.y); glow(q.x, q.y, 26, rgba(255, 200, 60, (int)(255 * (0.6 + 0.4 * std::sin(a.time * 5 + k.x)) * 0.6)));
    }
    Vec2 ex = Level::center(lv.exitTile.x, lv.exitTile.y);
    if (std::hypot(ex.x - p.x, ex.y - p.y) < 16 * TILE && lv.los(p.x, p.y, ex.x, ex.y)) { Vector2 q = toScreen(ex.x, ex.y); glow(q.x, q.y, 40, g.keysGot() >= TOTAL_KEYS ? rgba(60, 255, 120, 150) : rgba(255, 60, 50, 120)); }
    for (const Lamp& L : a.lamps) { float lvl = lampLevel(L, a.time); if (lvl > 0 && std::hypot(L.x - p.x, L.y - p.y) < 14 * TILE && lv.los(p.x, p.y, L.x, L.y)) { Vector2 q = toScreen(L.x, L.y); glow(q.x, q.y, 24, rgba(255, 220, 160, (int)(110 * lvl))); DrawCircle((int)q.x, (int)q.y, 3, rgba(255, 244, 214)); } }
}

static void drawHud(App& a) {
    Game& g = a.game; Player& p = g.player;
    panelBox(Rectangle{12, 10, 226, 92});
    for (int i = 0; i < TOTAL_KEYS; ++i) { bool got = i < g.keysGot(); float x = 46.0f + i * 50, y = 38; if (got) glow(x, y, 24, rgba(255, 200, 60, 160)); drawKeyIcon(x, y, 1.6f, got ? rgba(240, 204, 80) : rgba(70, 66, 60)); }
    DrawText(TextFormat("KEYS   %d / %d", g.keysGot(), TOTAL_KEYS), 26, 62, 18, rgba(214, 204, 188));
    DrawText(g.level->locationText(p.x, p.y).c_str(), 26, 82, 12, rgba(150, 146, 136));
    // heart-rate monitor
    float bx = 12, by = (float)H - 70, w = 196, h = 56; panelBox(Rectangle{bx, by, w, h});
    float bpm = 62 + 95 * (float)g.danger; Color col = rgba((int)lerpd(70, 255, g.danger), (int)lerpd(220, 40, g.danger), 70);
    Vector2 pts[90]; int n = 0; int span = (int)w - 16;
    for (int i = 0; i < span && n < 90; i += 2) { float tt = (float)(a.time * bpm / 60.0) - (float)(span - i) / span * 2.2f; float ph = tt - std::floor(tt); pts[n++] = Vector2{bx + 8 + i, by + h * 0.64f - ecgWave(ph) * h * 0.46f}; }
    DrawSplineLinear(pts, n, 2, col);
    if (!p.hidden && g.level->nearestCloset(p.x, p.y) >= 0) { const char* s = "[H]  Hide in closet"; int tw = MeasureText(s, 20); panelBox(Rectangle{W / 2.0f - tw / 2.0f - 14, H - 72.0f, (float)tw + 28, 34}, 140, rgba(60, 40, 40, 160)); DrawText(s, W / 2 - tw / 2, H - 65, 20, rgba(214, 204, 188)); }
    if (g.msgT > 0 && !g.msg.empty()) {
        float al = (float)clampd(g.msgT, 0, 1); int tw = MeasureText(g.msg.c_str(), 24);
        panelBox(Rectangle{W / 2.0f + 60 - tw / 2.0f - 17, 112, (float)tw + 34, 36}, (int)(150 * al), rgba(60, 40, 40, (int)(160 * al)));
        DrawText(g.msg.c_str(), W / 2 + 60 - tw / 2, 119, 24, Fade(rgba(232, 216, 200), al));
    }
    // objectives: a topological ordering of the objective DAG
    int oy = 112; for (int v : g.objectiveOrder) { if (v == 0) continue; bool done = g.objectiveDone(v); DrawText(TextFormat("%s %s", done ? "[x]" : "[ ]", Game::objectiveName(v)), 18, oy, 12, done ? rgba(110, 170, 120) : rgba(170, 160, 150)); oy += 14; }
    if (!a.spriteError.empty()) DrawText("sprites not loaded (see title screen)", W - 260, H - 18, 12, rgba(200, 70, 60));
    auto panel = [&](DynArray<std::string>& lines, int x, int y, int wpx, Color head) {
        panelBox(Rectangle{(float)x - 8, (float)y - 8, (float)wpx, (float)lines.size() * 17 + 14}, 185);
        for (std::size_t i = 0; i < lines.size(); ++i) DrawText(lines[i].c_str(), x, y + (int)i * 17, 13, i == 0 ? head : rgba(205, 198, 185));
    };
    if (g.showBrain) { DynArray<std::string> L = brainLines(g); panel(L, W - 640, 18, 630, rgba(230, 90, 80)); }
    if (a.showDsa) {
        if (a.time - a.dsaAt > 0.5) { a.dsaCache = dsaLines(g); a.dsaAt = a.time; }
        if (!a.benchDone) { runSortBenchmark(a.benchLines, 4000); a.benchDone = true; }
        DynArray<std::string> all = a.dsaCache; all.push_back(""); for (const std::string& s : a.benchLines) all.push_back(s);
        panel(all, 18, 150, W - 36, rgba(120, 200, 255));
    }
}

static void drawClosetView(App& a) {
    int slit = 36; DrawRectangle(0, 0, W, H / 2 - slit, BLACK); DrawRectangle(0, H / 2 + slit, W, H / 2 - slit, BLACK);
    for (int x = 0; x < W; x += 70) { DrawLine(x, 0, x, H / 2 - slit, rgba(25, 16, 10)); DrawLine(x, H / 2 + slit, x, H, rgba(25, 16, 10)); }
    DrawRectangle(0, H / 2 - slit - 1, W, 3, rgba(70, 48, 30)); DrawRectangle(0, H / 2 + slit - 1, W, 3, rgba(70, 48, 30));
    textCentered("You are hiding.  Don't move.  [H] leave", W / 2, H - 48, 20, rgba(110, 100, 95));
    (void)a;
}

static void drawLeaderboard(Game& g, int cx, int y, Color c) {
    DynArray<RouteBrain::Row> top = g.brain.topRuns(5);
    if (top.empty()) return;
    textCentered("BEST RUNS", cx, y, 16, c, false);
    for (std::size_t i = 0; i < top.size(); ++i) { int s = (int)top[i].seconds; textCentered(TextFormat("%d.  %s   %d:%02d", (int)i + 1, top[i].escaped ? "ESCAPED" : "survived", s / 60, s % 60), cx, y + 22 + (int)i * 18, 14, c, false); }
}

// ------------------------------------------------------------------ title screen: a one-point-perspective corridor
static Vector2 proj(double X, double Y, double z) { const double F = H * 0.95; return Vector2{(float)(W / 2.0 + X * F / z), (float)(H * 0.43 + Y * F / z)}; }
static void quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) { DrawTriangle(a, c, b, col); DrawTriangle(a, d, c, col); }

static void drawTitle(App& a, float dt) {
    double t = a.time; (void)dt;
    ClearBackground(rgba(4, 6, 8));
    const double halfW = 1.2, floorY = 1.0, ceilY = -1.0, slice = 2.0, zNear = 0.9, zFar = 40.0;
    double scroll = std::fmod(t * 0.8, slice);
    for (double z0 = zFar; z0 > zNear; z0 -= slice) {
        double za = z0 - scroll, zb = za - slice; if (zb < zNear) zb = zNear; if (za <= zNear) continue;
        int idx = (int)std::floor((z0 + t * 0.8) / slice); float fog = (float)clampd(1.0 - za / 34.0, 0.05, 1.0);
        int sh = (idx & 1) ? 8 : 0;
        quad(proj(-halfW, floorY, za), proj(halfW, floorY, za), proj(halfW, floorY, zb), proj(-halfW, floorY, zb), rgba((int)((92 + sh) * fog), (int)((98 + sh) * fog), (int)((92 + sh) * fog)));        // floor
        quad(proj(-halfW, ceilY, za), proj(halfW, ceilY, za), proj(halfW, ceilY, zb), proj(-halfW, ceilY, zb), rgba((int)(70 * fog), (int)(76 * fog), (int)(74 * fog)));                                  // ceiling
        Color wallCol = rgba((int)((74 + sh) * fog), (int)((98 + sh) * fog), (int)((94 + sh) * fog));
        quad(proj(-halfW, ceilY, za), proj(-halfW, floorY, za), proj(-halfW, floorY, zb), proj(-halfW, ceilY, zb), wallCol);
        quad(proj(halfW, ceilY, za), proj(halfW, floorY, za), proj(halfW, floorY, zb), proj(halfW, ceilY, zb), wallCol);
        quad(proj(-halfW, 0.35, za), proj(-halfW, floorY, za), proj(-halfW, floorY, zb), proj(-halfW, 0.35, zb), rgba((int)(40 * fog), (int)(70 * fog), (int)(70 * fog)));   // dark lower wall band
        quad(proj(halfW, 0.35, za), proj(halfW, floorY, za), proj(halfW, floorY, zb), proj(halfW, 0.35, zb), rgba((int)(40 * fog), (int)(70 * fog), (int)(70 * fog)));
        if ((idx % 4) == 1) {                                                                                        // doors
            Color door = rgba((int)(70 * fog), (int)(44 * fog), (int)(34 * fog));
            double zc0 = za - 0.25, zc1 = zb + 0.25; if (zc1 < zNear) continue;
            quad(proj(-halfW + 0.01, -0.45, zc0), proj(-halfW + 0.01, floorY, zc0), proj(-halfW + 0.01, floorY, zc1), proj(-halfW + 0.01, -0.45, zc1), door);
        }
        if ((idx % 3) == 0) {                                                                                         // ceiling lamps, some flickering
            bool dead = (idx % 9) == 0; double fl = std::sin(t * 17 + idx * 3.1) * std::sin(t * 7.3 + idx);
            if (!dead && fl < 0.6) { Vector2 p1 = proj(-0.3, ceilY + 0.02, za - 0.3), p2 = proj(0.3, ceilY + 0.02, za - 0.3), p3 = proj(0.3, ceilY + 0.02, za - 0.9), p4 = proj(-0.3, ceilY + 0.02, za - 0.9); quad(p1, p2, p3, p4, rgba(255, 246, 220)); glow((p1.x + p2.x) / 2, (p1.y + p3.y) / 2, 40 / (float)std::max(1.0, za * 0.2) + 20, rgba(255, 240, 200, 110)); }
        }
    }
    // the thing at the end of the hallway: walks closer in a 10 s loop, then vanishes
    double ph = std::fmod(t, 10.0);
    if (ph > 3.0 && ph < 8.6) {
        double k = (ph - 3.0) / 5.6, z = 24.0 - 19.0 * k * k; Vector2 base = proj(0, floorY, z), top = proj(0, -0.85, z); float hh = base.y - top.y, ww = hh * 0.28f;
        DrawRectangle((int)(base.x - ww / 2), (int)top.y, (int)ww, (int)hh, rgba(6, 4, 4)); DrawCircle((int)base.x, (int)(top.y + hh * 0.1), hh * 0.12f, rgba(8, 5, 5));
        glow(base.x - hh * 0.04f, top.y + hh * 0.1f, hh * 0.12f + 6, rgba(255, 40, 30, 200)); glow(base.x + hh * 0.04f, top.y + hh * 0.1f, hh * 0.12f + 6, rgba(255, 40, 30, 200));
    }
    DrawRectangleGradientV(0, 0, W, H / 3, rgba(0, 0, 0, 130), rgba(0, 0, 0, 0));
    // title, dripping blood (centered on W)
    int titleY = (int)(H * 0.11);
    textCentered("THE LAST WARD", W / 2 + 4, titleY + 4, 112, rgba(30, 0, 0), false);
    textCentered("THE LAST WARD", W / 2, titleY, 112, rgba(190, 14, 14), false);
    float dripStartX = W / 2.0f - (11 * 70) / 2.0f;
    for (int i = 0; i < 12; ++i) {
        float x = dripStartX + i * 70, len = 22 + (float)((std::sin(t * 0.7 + i * 2.1) * 0.5 + 0.5) * 70) + (float)(hash2(i, 5) % 30);
        DrawRectangle((int)x, titleY + 100, 3, (int)len, rgba(170, 12, 12)); DrawCircle((int)x + 1, titleY + 100 + (int)len, 5, rgba(170, 12, 12));
    }
    textCentered("A hospital.  Four keys.  Something is dripping behind you.", W / 2, titleY + 142, 24, rgba(205, 200, 190));
    // play button
    Rectangle btn{W / 2.0f - 140, H / 2.0f + 6, 280, 74}; Vector2 mp = GetMousePosition(); bool hover = CheckCollisionPointRec(mp, btn);
    DrawRectangleRounded(Rectangle{btn.x - 6, btn.y - 6, btn.width + 12, btn.height + 12}, 0.2f, 8, BLACK);
    DrawRectangleRounded(btn, 0.2f, 8, hover ? rgba(150, 12, 12) : rgba(104, 8, 8)); DrawRectangleRoundedLines(btn, 0.2f, 8, rgba(210, 30, 30));
    textCentered("PLAY", W / 2, (int)btn.y + 12, 52, rgba(214, 190, 186));
    textCentered("WASD move   -   Mouse aims the flashlight   -   H hide in closets   -   F3 / F4 / F5 debug", W / 2, H - 36, 18, rgba(190, 184, 172));
    drawLeaderboard(a.game, W - 150, H - 150, rgba(200, 190, 180));
    if (!a.spriteError.empty()) {
        DrawRectangle(0, 0, W, 64, rgba(0, 0, 0, 200));
        textCentered("Character sprites NOT loaded - showing the simple drawn characters", W / 2, 6, 24, rgba(235, 90, 80), false);
        textCentered("Put survivor.png and monster.png in an 'assets' folder next to the game", W / 2, 34, 16, rgba(225, 215, 200), false);
        textCentered(a.spriteError.substr(0, 130).c_str(), W / 2, 50, 12, rgba(180, 130, 120), false);
    }
}

static void drawDead(App& a) {
    Game& g = a.game; double t = g.deadT;
    ClearBackground(((int)(t * 30) % 2) ? rgba(20, 0, 0) : rgba(60, 0, 0));
    double k = 1.0 + std::max(0.0, 0.7 - t) * 0.8, off = std::max(0.0, 1.4 - t) * 14;
    if (a.monsterSheet.ok) {
        const Sheet& s = a.monsterSheet; float hh = (float)(H * 1.05 * std::min(k, 1.6) / 1.3), ww = hh * s.cw / s.ch;
        Rectangle src{0, (float)s.row[(int)Face::Down] * s.ch, s.cw, s.ch};
        DrawTexturePro(s.tex, src, Rectangle{(float)(W / 2.0 - ww / 2 + a.fxRng.uniform(-off, off)), (float)(H - hh + 30 + a.fxRng.uniform(-off, off)), ww, hh}, Vector2{0, 0}, 0, WHITE);
    } else {
        float cx = (float)(W / 2 + a.fxRng.uniform(-off, off)), cy = (float)(H / 2 + 40 + a.fxRng.uniform(-off, off)); float r = (float)(150 * std::min(k, 1.6));
        DrawCircle((int)cx, (int)cy, r, rgba(24, 4, 4)); glow(cx - r * 0.35f, cy - r * 0.1f, r * 0.3f, rgba(255, 40, 30, 230)); glow(cx + r * 0.35f, cy - r * 0.1f, r * 0.3f, rgba(255, 40, 30, 230));
    }
    if (t > 1.6) {
        DrawRectangle(0, 0, W, H, rgba(0, 0, 0, (int)(clampd((t - 1.6) / 0.8, 0, 1) * 215)));
        textCentered("YOU DIED", W / 2, H / 2 - 100, 96, rgba(190, 15, 15));
        if (!g.deathText.empty()) textCentered(g.deathText.c_str(), W / 2, H / 2 + 10, 26, rgba(200, 180, 170));
        textCentered("Press R to try again   -   ESC for the title screen", W / 2, H / 2 + 60, 20, rgba(160, 150, 145));
        textCentered(TextFormat("It is learning from you...   aggression x%.2f", g.aggression()), W / 2, H / 2 + 92, 20, rgba(150, 40, 40));
        drawLeaderboard(g, W / 2, H / 2 + 130, rgba(190, 170, 160));
    }
}

static void drawWin(App& a) {
    Game& g = a.game; double t = g.winT; float al = (float)clampd(t / 1.5, 0, 1);
    ClearBackground(rgba(8, 12, 10)); DrawRectangle(0, 0, W, H, rgba((int)(230 * al * 0.9), (int)(235 * al * 0.9), (int)(210 * al * 0.9)));
    textCentered("YOU ESCAPED", W / 2, H / 2 - 100, 96, Fade(rgba(20, 80, 40), al), false);
    textCentered("Morning light.  The dripping finally stops...", W / 2, H / 2 + 10, 26, Fade(rgba(40, 60, 50), al), false);
    textCentered("Press R to play again   -   ESC for the title screen", W / 2, H / 2 + 60, 20, Fade(rgba(60, 80, 70), al), false);
    drawLeaderboard(g, W / 2, H / 2 + 110, Fade(rgba(40, 70, 55), al));
}

static void drawPlayScreen(App& a, float dt) {
    Game& g = a.game; Vector2 cam = camOf(a);
    drawWorld(a, cam, dt);
    // film grain + vignettes
    for (int i = 0; i < 70; ++i) { int gr = a.fxRng.randint(10, 32); DrawRectangle(a.fxRng.randint(0, W), a.fxRng.randint(0, H), 2, 2, rgba(gr, gr, gr, 120)); }
    if (g.danger > 0.05) DrawTexture(a.vignetteRed, 0, 0, Fade(WHITE, (float)clampd(g.danger * (0.8 + 0.2 * std::sin(a.time * 9)), 0, 1)));
    DrawTexture(a.vignette, 0, 0, WHITE);
    if (g.player.hidden) drawClosetView(a);
    else { Vector2 mp = GetMousePosition(); DrawCircleLines((int)mp.x, (int)mp.y, 7, rgba(210, 210, 200)); DrawCircle((int)mp.x, (int)mp.y, 1, rgba(210, 210, 200)); }
    drawHud(a);
}

// ------------------------------------------------------------------ main
static void startRun(App& a) {
    a.game.startRun(); bakeLevel(a); a.audio.playMusic(2, 0.35f);
    a.playerFade = PoseFade(); a.monsterFade = PoseFade();
    a.dust.clear(); for (int i = 0; i < 60; ++i) a.dust.push_back(Dust{(float)a.fxRng.uniform(0, Level::W * TILE), (float)a.fxRng.uniform(0, Level::H * TILE), (float)a.fxRng.uniform(-6, 6), (float)a.fxRng.uniform(-4, 4)});
    HideCursor(); a.mouseHidden = true;
}
static void toTitle(App& a) { a.game.brain.save(); a.game.state = State::Title; ShowCursor(); a.mouseHidden = false; a.audio.playMusic(1, 0.65f); }

int run(int argc, char** argv) {
    (void)argc; (void)argv;
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_BORDERLESS_WINDOWED_MODE);
    InitWindow(W, H, "THE LAST WARD");
    SetWindowSize(W, H);
    SetExitKey(KEY_NULL);                                   // ESC is handled by the game (title / quit)
    SetTargetFPS(60);
    App app("monster_brain.lwb");
    Game& g = app.game;
    app.audio.init(g.rng);
    std::string e1, e2;
    bool okS = loadSheet(app.survivor, "survivor", 4, 3, 236.0 / 348.0, "survivor", e1);
    bool okM = loadSheet(app.monsterSheet, "monster", 6, 3, 642.0 / 534.0, "monster", e2);
    if (!okS || !okM) { app.survivor.ok = app.monsterSheet.ok = false; app.spriteError = !okS ? e1 : e2; std::printf("[sprites] NOT loaded -> simple drawn characters. Reason: %s\n", app.spriteError.c_str()); }
    else std::printf("[sprites] loaded survivor + monster sheets\n");
    app.levelRT = LoadRenderTexture(Level::W * TILE, Level::H * TILE);
    app.lightRT = LoadRenderTexture(W / 2, H / 2); SetTextureFilter(app.lightRT.texture, TEXTURE_FILTER_BILINEAR);
    Image vi = GenImageGradientRadial(W, H, 0.45f, rgba(0, 0, 0, 0), rgba(0, 0, 0, 215)); app.vignette = LoadTextureFromImage(vi); UnloadImage(vi);
    Image vr = GenImageGradientRadial(W, H, 0.5f, rgba(160, 0, 0, 0), rgba(160, 0, 0, 200)); app.vignetteRed = LoadTextureFromImage(vr); UnloadImage(vr);
    bakeLevel(app);
    app.audio.playMusic(1, 0.65f);

    while (!WindowShouldClose()) {
        float dt = std::min(GetFrameTime(), 0.05f); app.time += dt;
        app.audio.update();
        // ---- input
        if (IsKeyPressed(KEY_F3)) g.showBrain = !g.showBrain;
        if (IsKeyPressed(KEY_F5)) app.showDsa = !app.showDsa;
        if (IsKeyPressed(KEY_F4)) { g.brain.forget(); g.monster.ctx.clear(); g.monster.patrolPlan.clear(); g.say("The monster forgets everything it learned...", 2.5); }
        if (IsKeyPressed(KEY_ESCAPE)) { if (g.state == State::Title) break; toTitle(app); }
        if (g.state == State::Title) {
            Rectangle btn{W / 2.0f - 140, H / 2.0f + 6, 280, 74};
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), btn))) startRun(app);
        } else if (g.state == State::Play) {
            Input in; in.dx = (IsKeyDown(KEY_D) ? 1 : 0) - (IsKeyDown(KEY_A) ? 1 : 0); in.dy = (IsKeyDown(KEY_S) ? 1 : 0) - (IsKeyDown(KEY_W) ? 1 : 0);
            Vector2 mp = GetMousePosition(); in.aim = std::atan2(mp.y - H / 2.0, mp.x - W / 2.0); in.hidePressed = IsKeyPressed(KEY_H);
            g.update(dt, in);
            for (Dust& d : app.dust) { d.x += d.vx * dt; d.y += d.vy * dt; if (d.x < 0) d.x += Level::W * TILE; if (d.y < 0) d.y += Level::H * TILE; if (d.x > Level::W * TILE) d.x -= Level::W * TILE; if (d.y > Level::H * TILE) d.y -= Level::H * TILE; }
            app.audio.setVolume((float)g.musicVolume);
            if (g.state != State::Play) { ShowCursor(); app.mouseHidden = false; }
        } else {
            g.update(dt, Input());
            if (IsKeyPressed(KEY_R)) startRun(app);
        }
        while (!g.sounds.isEmpty()) app.audio.play(g.sounds.dequeue(), g.player.x, g.player.y);      // drain the sound-event queue

        // ---- draw
        BeginDrawing();
        switch (g.state) {
            case State::Title: drawTitle(app, dt); break;
            case State::Play: drawPlayScreen(app, dt); break;
            case State::Dead: drawDead(app); break;
            case State::Win: drawWin(app); break;
        }
        EndDrawing();
    }
    g.brain.save();
    app.audio.stopMusic();
    CloseWindow();
    return 0;
}

#ifndef LASTWARD_NO_MAIN
int main(int argc, char** argv) { return run(argc, argv); }
#endif
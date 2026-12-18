// A do-nothing stand-in for raylib, used ONLY to run the game's front end (main.cpp) headlessly in tests:
// every call is accepted, PNG sizes are read for real, input comes from a script, and the strings drawn are recorded.
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <sys/stat.h>
#include "raylib.h"

namespace stub {
long frame = 0, maxFrames = 3000; std::set<std::string> texts; long drawCalls = 0, soundsPlayed = 0, tris = 0;
int nextId = 1; bool cursorHidden = false; int blendDepth = 0, texDepth = 0, modeDepth = 0, maxBlendDepth = 0;
bool (*pressed)(int key, long frame) = nullptr; bool (*down)(int key, long frame) = nullptr; Vector2 (*mouse)(long frame) = nullptr;
}
static unsigned be32(const unsigned char* p) { return (unsigned(p[0]) << 24) | (unsigned(p[1]) << 16) | (unsigned(p[2]) << 8) | p[3]; }

extern "C" {
void SetConfigFlags(unsigned int) {}
void InitWindow(int, int, const char*) {}
void CloseWindow(void) {}
bool WindowShouldClose(void) { return stub::frame >= stub::maxFrames; }
void SetExitKey(int) {}
void SetTargetFPS(int) {}
float GetFrameTime(void) { return 1.0f / 60.0f; }
void BeginDrawing(void) { ++stub::frame; }
void EndDrawing(void) { if (stub::modeDepth || stub::texDepth || stub::blendDepth) { std::fprintf(stderr, "UNBALANCED begin/end at frame %ld (mode %d tex %d blend %d)\n", stub::frame, stub::modeDepth, stub::texDepth, stub::blendDepth); std::exit(3); } }
void ClearBackground(Color) {}
void BeginMode2D(Camera2D) { ++stub::modeDepth; } void EndMode2D(void) { --stub::modeDepth; }
void BeginTextureMode(RenderTexture2D) { ++stub::texDepth; } void EndTextureMode(void) { --stub::texDepth; }
void BeginBlendMode(int) { ++stub::blendDepth; stub::maxBlendDepth = std::max(stub::maxBlendDepth, stub::blendDepth); } void EndBlendMode(void) { --stub::blendDepth; }
void ShowCursor(void) { stub::cursorHidden = false; } void HideCursor(void) { stub::cursorHidden = true; }
bool IsKeyPressed(int k) { return stub::pressed && stub::pressed(k, stub::frame); }
bool IsKeyDown(int k) { return stub::down && stub::down(k, stub::frame); }
bool IsMouseButtonPressed(int) { return false; }
Vector2 GetMousePosition(void) { return stub::mouse ? stub::mouse(stub::frame) : Vector2{512, 320}; }
bool CheckCollisionPointRec(Vector2 p, Rectangle r) { return p.x >= r.x && p.y >= r.y && p.x <= r.x + r.width && p.y <= r.y + r.height; }
bool FileExists(const char* f) { struct stat s; return stat(f, &s) == 0 && S_ISREG(s.st_mode); }
bool DirectoryExists(const char* f) { struct stat s; return stat(f, &s) == 0 && S_ISDIR(s.st_mode); }
const char* GetApplicationDirectory(void) { return "./"; }
FilePathList LoadDirectoryFiles(const char*) { return FilePathList{0, 0, nullptr}; }
void UnloadDirectoryFiles(FilePathList) {}
Image LoadImage(const char* f) {
    Image im{}; FILE* fp = std::fopen(f, "rb"); if (!fp) return im; unsigned char h[32]; size_t n = std::fread(h, 1, 32, fp); std::fclose(fp);
    if (n < 24 || std::memcmp(h + 1, "PNG", 3) != 0) return im;
    im.width = (int)be32(h + 16); im.height = (int)be32(h + 20); im.mipmaps = 1; im.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8; im.data = std::malloc(4); return im;
}
void UnloadImage(Image im) { std::free(im.data); }
Image GenImageGradientRadial(int w, int h, float, Color, Color) { Image im{}; im.width = w; im.height = h; im.mipmaps = 1; im.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8; im.data = std::malloc(4); return im; }
Texture2D LoadTextureFromImage(Image im) { Texture2D t{}; t.id = (unsigned)stub::nextId++; t.width = im.width; t.height = im.height; t.mipmaps = 1; return t; }
RenderTexture2D LoadRenderTexture(int w, int h) { RenderTexture2D r{}; r.id = (unsigned)stub::nextId++; r.texture.id = (unsigned)stub::nextId++; r.texture.width = w; r.texture.height = h; return r; }
void SetTextureFilter(Texture2D, int) {}
void DrawTexture(Texture2D, int, int, Color) { ++stub::drawCalls; }
void DrawTextureRec(Texture2D, Rectangle, Vector2, Color) { ++stub::drawCalls; }
void DrawTexturePro(Texture2D t, Rectangle src, Rectangle dst, Vector2, float, Color) {
    ++stub::drawCalls; if (t.id == 0 || dst.width < 0 || dst.height < 0 || src.width == 0 || src.height == 0) { std::fprintf(stderr, "bad DrawTexturePro\n"); std::exit(4); }
    if (t.width > 0 && (std::fabs(src.x) > t.width + 1 || src.y > t.height + 1 || src.y + std::fabs(src.height) > t.height + 1 || (src.width > 0 && src.x + src.width > t.width + 1))) { std::fprintf(stderr, "DrawTexturePro source outside texture: %.0f,%.0f %.0fx%.0f in %dx%d\n", src.x, src.y, src.width, src.height, t.width, t.height); std::exit(5); }
}
void DrawCircle(int, int, float, Color) { ++stub::drawCalls; } void DrawCircleLines(int, int, float, Color) { ++stub::drawCalls; }
void DrawCircleGradient(int, int, float, Color, Color) { ++stub::drawCalls; } void DrawEllipse(int, int, float, float, Color) { ++stub::drawCalls; }
void DrawLine(int, int, int, int, Color) { ++stub::drawCalls; } void DrawRectangle(int, int, int, int, Color) { ++stub::drawCalls; }
void DrawRectangleLines(int, int, int, int, Color) { ++stub::drawCalls; } void DrawRectangleGradientV(int, int, int, int, Color, Color) { ++stub::drawCalls; }
void DrawRectangleRounded(Rectangle, float, int, Color) { ++stub::drawCalls; } void DrawRectangleRoundedLines(Rectangle, float, int, Color) { ++stub::drawCalls; }
void DrawSplineLinear(const Vector2*, int n, float, Color) { if (n < 2) { std::fprintf(stderr, "spline needs 2 points\n"); std::exit(6); } ++stub::drawCalls; }
void DrawTriangle(Vector2, Vector2, Vector2, Color) { ++stub::tris; } void DrawTriangleFan(const Vector2*, int n, Color) { if (n < 3) { std::fprintf(stderr, "fan needs 3 points\n"); std::exit(7); } ++stub::tris; }
void DrawText(const char* s, int, int, int, Color) { stub::texts.insert(s); ++stub::drawCalls; }
int MeasureText(const char* s, int size) { return (int)std::strlen(s) * size / 2; }
Color Fade(Color c, float) { return c; }
const char* TextFormat(const char* fmt, ...) { static char bufs[4][512]; static int i = 0; char* b = bufs[i++ & 3]; va_list a; va_start(a, fmt); std::vsnprintf(b, 512, fmt, a); va_end(a); return b; }
void* MemAlloc(unsigned int n) { return std::malloc(n); } void MemFree(void* p) { std::free(p); }
void InitAudioDevice(void) {} bool IsAudioDeviceReady(void) { return true; }
Sound LoadSoundFromWave(Wave w) { if (w.sampleSize != 16 || w.channels != 2 || w.frameCount == 0 || !w.data) { std::fprintf(stderr, "bad wave\n"); std::exit(8); } volatile char c = 0; for (unsigned i = 0; i < w.frameCount * 4; i += 997) c = ((char*)w.data)[i]; (void)c; Sound s{}; s.frameCount = w.frameCount; return s; }
Sound LoadSoundAlias(Sound s) { return s; }
void SetSoundVolume(Sound, float v) { if (v < 0 || v > 1.0001f) { std::fprintf(stderr, "bad volume %f\n", v); std::exit(9); } }
void SetSoundPan(Sound, float p) { if (p < 0 || p > 1.0001f) { std::fprintf(stderr, "bad pan %f\n", p); std::exit(10); } }
void PlaySound(Sound) { ++stub::soundsPlayed; } void StopSound(Sound) {} bool IsSoundPlaying(Sound) { return false; }
Music LoadMusicStream(const char*) { return Music{}; } void PlayMusicStream(Music) {} void StopMusicStream(Music) {} void UpdateMusicStream(Music) {} void SetMusicVolume(Music, float) {}
}

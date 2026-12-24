/* mock_raylib.c: fake raylib (everything is a no-op) to run the front-end headless (no GPU): catches crashes, memory errors, NaN. */
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* ---- control from the driver ---- */
int mock_sw = 1280, mock_sh = 720; Vector2 mock_mouse; bool mock_down, mock_pressed, mock_released; float mock_wheel;
bool mock_key[512], mock_keydown[512]; int mock_chars[32], mock_nchars; bool mock_fullscreen;
long mock_draw_calls, mock_bad_calls; bool mock_dropped; char mock_drop_path[256]; char mock_clipboard[64];
static Camera3D g_cam;

static bool fin(float v) { return isfinite(v) && fabsf(v) < 1e7f; }
static void c3(Vector3 v, const char* fn) { mock_draw_calls++; if (!fin(v.x) || !fin(v.y) || !fin(v.z)) { mock_bad_calls++; if (mock_bad_calls < 5) fprintf(stderr, "NaN/inf in %s\n", fn); } }
static void cf(float v, const char* fn) { if (!fin(v)) { mock_bad_calls++; if (mock_bad_calls < 5) fprintf(stderr, "NaN/inf scalar in %s\n", fn); } }

void InitWindow(int w, int h, const char* t) { (void)w; (void)h; (void)t; } void CloseWindow(void) {} bool WindowShouldClose(void) { return false; }
void SetConfigFlags(unsigned f) { (void)f; } void SetExitKey(int k) { (void)k; } void SetTargetFPS(int f) { (void)f; }
void ToggleFullscreen(void) { mock_fullscreen = !mock_fullscreen; } bool IsWindowFullscreen(void) { return mock_fullscreen; }
int GetScreenWidth(void) { return mock_sw; } int GetScreenHeight(void) { return mock_sh; } float GetFrameTime(void) { return 1.0f / 60.0f; }
void BeginDrawing(void) {} void EndDrawing(void) {} void ClearBackground(Color c) { (void)c; }
void BeginMode2D(Camera2D c) { cf(c.zoom, "BeginMode2D"); } void EndMode2D(void) {}
void BeginMode3D(Camera3D c) { g_cam = c; c3(c.position, "cam.position"); c3(c.target, "cam.target"); c3(c.up, "cam.up"); cf(c.fovy, "cam.fovy"); } void EndMode3D(void) {}
void BeginTextureMode(RenderTexture2D t) { (void)t; } void EndTextureMode(void) {} void BeginShaderMode(Shader s) { (void)s; } void EndShaderMode(void) {}
void BeginBlendMode(int m) { (void)m; } void EndBlendMode(void) {}
Vector2 GetMousePosition(void) { return mock_mouse; } float GetMouseWheelMove(void) { return mock_wheel; }
bool IsKeyDown(int k) { return mock_keydown[k & 511]; } bool IsKeyPressed(int k) { return mock_key[k & 511]; }
bool IsMouseButtonDown(int b) { (void)b; return mock_down; } bool IsMouseButtonPressed(int b) { (void)b; return mock_pressed; } bool IsMouseButtonReleased(int b) { (void)b; return mock_released; }
int GetCharPressed(void) { if (mock_nchars > 0) { int c = mock_chars[0]; memmove(mock_chars, mock_chars + 1, sizeof(int) * (size_t)(--mock_nchars)); return c; } return 0; }
bool IsFileDropped(void) { return mock_dropped; }
FilePathList LoadDroppedFiles(void) { static char* paths[1]; paths[0] = mock_drop_path; FilePathList f = { 1, paths }; mock_dropped = false; return f; } void UnloadDroppedFiles(FilePathList f) { (void)f; }
void SetClipboardText(const char* t) { snprintf(mock_clipboard, sizeof mock_clipboard, "%s", t); }
const char* GetClipboardText(void) { return mock_clipboard; }
Shader LoadShaderFromMemory(const char* v, const char* f) { (void)v; (void)f; Shader s = { 5, NULL }; return s; } void UnloadShader(Shader s) { (void)s; }
int GetShaderLocation(Shader s, const char* n) { (void)s; (void)n; return 1; } void SetShaderValue(Shader s, int l, const void* v, int t) { (void)s; (void)l; (void)v; (void)t; }
RenderTexture2D LoadRenderTexture(int w, int h) { RenderTexture2D t; memset(&t, 0, sizeof t); t.id = 3; t.texture.id = 4; t.texture.width = w; t.texture.height = h; return t; } void UnloadRenderTexture(RenderTexture2D t) { (void)t; }
Texture2D LoadTexture(const char* p) { (void)p; Texture2D t = { 7, 128, 128, 1, 1 }; return t; } Texture2D LoadTextureFromImage(Image i) { Texture2D t = { 8, i.width, i.height, 1, 1 }; return t; }
void UnloadTexture(Texture2D t) { (void)t; } void SetTextureFilter(Texture2D t, int f) { (void)t; (void)f; } void SetTextureWrap(Texture2D t, int f) { (void)t; (void)f; }
void DrawTexturePro(Texture2D t, Rectangle s, Rectangle d, Vector2 o, float r, Color c) { (void)t; (void)s; (void)o; (void)c; cf(d.x, "DrawTexturePro"); cf(d.width, "DrawTexturePro"); cf(r, "DrawTexturePro"); mock_draw_calls++; }
Image LoadImage(const char* p) { (void)p; Image i; memset(&i, 0, sizeof i); i.data = malloc(16); i.width = 300; i.height = 200; return i; } void UnloadImage(Image i) { free(i.data); }
void ImageCrop(Image* i, Rectangle r) { i->width = (int)r.width; i->height = (int)r.height; } void ImageResize(Image* i, int w, int h) { i->width = w; i->height = h; } bool ExportImage(Image i, const char* p) { (void)i; FILE* f = fopen(p, "wb"); if (f) { fputs("x", f); fclose(f); } return true; }
Mesh GenMeshCube(float a, float b, float c) { (void)a; (void)b; (void)c; Mesh m = { 24 }; return m; } Mesh GenMeshSphere(float r, int a, int b) { (void)r; (void)a; (void)b; Mesh m = { 100 }; return m; } Mesh GenMeshCylinder(float r, float h, int s) { (void)r; (void)h; (void)s; Mesh m = { 60 }; return m; }
Model LoadModelFromMesh(Mesh m) { (void)m; Model x = { 1 }; return x; } Model LoadModel(const char* p) { (void)p; Model x = { 0 }; return x; } void UnloadModel(Model m) { (void)m; } BoundingBox GetModelBoundingBox(Model m) { (void)m; BoundingBox b = { { 0, 0, 0 }, { 1, 1, 1 } }; return b; }
void DrawModelEx(Model m, Vector3 p, Vector3 a, float ang, Vector3 s, Color c) { (void)m; (void)c; c3(p, "DrawModelEx.pos"); c3(a, "DrawModelEx.axis"); c3(s, "DrawModelEx.scale"); cf(ang, "DrawModelEx.angle"); }
void DrawCube(Vector3 p, float a, float b, float c, Color k) { (void)k; c3(p, "DrawCube"); cf(a, "DrawCube"); cf(b, "DrawCube"); cf(c, "DrawCube"); } void DrawCubeWires(Vector3 p, float a, float b, float c, Color k) { (void)k; c3(p, "DrawCubeWires"); cf(a, "w"); cf(b, "w"); cf(c, "w"); }
void DrawPlane(Vector3 p, Vector2 s, Color c) { (void)c; c3(p, "DrawPlane"); cf(s.x, "DrawPlane"); cf(s.y, "DrawPlane"); }
void DrawLine3D(Vector3 a, Vector3 b, Color c) { (void)c; c3(a, "DrawLine3D"); c3(b, "DrawLine3D"); } void DrawTriangle3D(Vector3 a, Vector3 b, Vector3 c, Color k) { (void)k; c3(a, "DrawTriangle3D"); c3(b, "DrawTriangle3D"); c3(c, "DrawTriangle3D"); }
void DrawCircle3D(Vector3 p, float r, Vector3 a, float ang, Color c) { (void)c; c3(p, "DrawCircle3D"); c3(a, "DrawCircle3D"); cf(r, "DrawCircle3D"); cf(ang, "DrawCircle3D"); }
void DrawCylinderEx(Vector3 a, Vector3 b, float r0, float r1, int s, Color c) { (void)s; (void)c; c3(a, "DrawCylinderEx"); c3(b, "DrawCylinderEx"); cf(r0, "DrawCylinderEx"); cf(r1, "DrawCylinderEx"); }
void DrawCircle(int x, int y, float r, Color c) { (void)x; (void)y; (void)c; cf(r, "DrawCircle"); mock_draw_calls++; } void DrawCircleLines(int x, int y, float r, Color c) { (void)x; (void)y; (void)c; cf(r, "DrawCircleLines"); }
void DrawRectangle(int x, int y, int w, int h, Color c) { (void)x; (void)y; (void)w; (void)h; (void)c; mock_draw_calls++; } void DrawRectangleRec(Rectangle r, Color c) { (void)c; cf(r.x, "DrawRectangleRec"); cf(r.width, "DrawRectangleRec"); }
void DrawRectangleLines(int x, int y, int w, int h, Color c) { (void)x; (void)y; (void)w; (void)h; (void)c; } void DrawRectangleLinesEx(Rectangle r, float t, Color c) { (void)c; cf(r.x, "DrawRectangleLinesEx"); cf(t, "DrawRectangleLinesEx"); }
void DrawText(const char* t, int x, int y, int s, Color c) { (void)t; (void)x; (void)y; (void)s; (void)c; mock_draw_calls++; } int MeasureText(const char* t, int s) { return (int)strlen(t) * s / 2; }
Color ColorFromHSV(float h, float s, float v) { (void)h; (void)s; (void)v; return (Color){ 200, 100, 50, 255 }; }
void InitAudioDevice(void) {} void CloseAudioDevice(void) {} bool IsAudioDeviceReady(void) { return true; } void SetMasterVolume(float v) { cf(v, "SetMasterVolume"); }
Sound LoadSoundFromWave(Wave w) { if (!w.data || w.frameCount == 0) { fprintf(stderr, "bad wave\n"); mock_bad_calls++; } Sound s = { w.frameCount }; return s; } Sound LoadSound(const char* p) { (void)p; Sound s = { 0 }; return s; }
void UnloadSound(Sound s) { (void)s; } void PlaySound(Sound s) { (void)s; } void SetSoundVolume(Sound s, float v) { (void)s; cf(v, "SetSoundVolume"); } void UnloadWave(Wave w) { free(w.data); }
Music LoadMusicStream(const char* p) { (void)p; Music m = { 0, false }; return m; } void UnloadMusicStream(Music m) { (void)m; } void PlayMusicStream(Music m) { (void)m; } void UpdateMusicStream(Music m) { (void)m; } void SetMusicVolume(Music m, float v) { (void)m; (void)v; }
void* MemAlloc(unsigned n) { return calloc(1, n); } void TraceLog(int l, const char* f, ...) { (void)l; (void)f; }
unsigned rlGetShaderIdDefault(void) { return 1; } void rlPushMatrix(void) {} void rlPopMatrix(void) {} void rlTranslatef(float x, float y, float z) { cf(x, "rlTranslatef"); cf(y, "rlTranslatef"); cf(z, "rlTranslatef"); }
void rlRotatef(float a, float x, float y, float z) { cf(a, "rlRotatef"); (void)x; (void)y; (void)z; } void rlScalef(float x, float y, float z) { (void)x; (void)y; (void)z; } void rlDisableDepthMask(void) {} void rlEnableDepthMask(void) {}

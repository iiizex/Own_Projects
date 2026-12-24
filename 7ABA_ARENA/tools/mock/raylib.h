#ifndef RAYLIB_STUB_H
#define RAYLIB_STUB_H
#include <stdbool.h>
#include <math.h>
#define PI 3.14159265358979323846f
#define RAD2DEG (180.0f/PI)
#define CLITERAL(type) (type)
typedef struct Vector2 { float x, y; } Vector2;
typedef struct Vector3 { float x, y, z; } Vector3;
typedef struct Color { unsigned char r, g, b, a; } Color;
typedef struct Rectangle { float x, y, width, height; } Rectangle;
typedef struct Texture { unsigned id; int width, height, mipmaps, format; } Texture, Texture2D;
typedef struct RenderTexture { unsigned id; Texture texture; Texture depth; } RenderTexture, RenderTexture2D;
typedef struct Camera2D { Vector2 offset, target; float rotation, zoom; } Camera2D;
typedef struct Camera3D { Vector3 position, target, up; float fovy; int projection; } Camera3D, Camera;
typedef struct Ray { Vector3 position, direction; } Ray;
typedef struct Shader { unsigned id; int *locs; } Shader;
typedef struct Mesh { int vertexCount; } Mesh;
typedef struct Model { int meshCount; } Model;
typedef struct BoundingBox { Vector3 min, max; } BoundingBox;
typedef struct Image { void* data; int width, height, mipmaps, format; } Image;
typedef struct Wave { unsigned frameCount, sampleRate, sampleSize, channels; void* data; } Wave;
typedef struct Sound { unsigned frameCount; } Sound;
typedef struct Music { unsigned frameCount; bool looping; } Music;
typedef struct FilePathList { unsigned count; char** paths; } FilePathList;
typedef struct _unused_color_anchor { int x; } _unused_color_anchor;
enum { SHADER_UNIFORM_FLOAT, SHADER_UNIFORM_VEC2 };
enum { TEXTURE_FILTER_POINT = 0, TEXTURE_FILTER_BILINEAR = 1 }; enum { TEXTURE_WRAP_REPEAT = 0, TEXTURE_WRAP_CLAMP = 1 };
enum { BLEND_ALPHA = 0, BLEND_ADDITIVE = 1 }; enum { CAMERA_PERSPECTIVE = 0 };
enum { FLAG_VSYNC_HINT = 0x40, FLAG_WINDOW_RESIZABLE = 4, FLAG_MSAA_4X_HINT = 0x20 };
enum { LOG_INFO = 3, LOG_WARNING = 4 };
enum { MOUSE_BUTTON_LEFT = 0 };
enum { KEY_NULL = 0, KEY_SPACE = 32, KEY_C = 67, KEY_F = 70, KEY_P = 80, KEY_V = 86, KEY_ESCAPE = 256, KEY_ENTER = 257, KEY_TAB = 258, KEY_BACKSPACE = 259, KEY_LEFT_CONTROL = 341, KEY_F11 = 300, KEY_LEFT_SHIFT = 340 };
void InitWindow(int,int,const char*); void CloseWindow(void); bool WindowShouldClose(void); void SetConfigFlags(unsigned);
void SetExitKey(int); void SetTargetFPS(int); void ToggleFullscreen(void); bool IsWindowFullscreen(void);
int GetScreenWidth(void); int GetScreenHeight(void); float GetFrameTime(void);
void BeginDrawing(void); void EndDrawing(void); void ClearBackground(Color);
void BeginMode2D(Camera2D); void EndMode2D(void); void BeginMode3D(Camera3D); void EndMode3D(void);
void BeginTextureMode(RenderTexture2D); void EndTextureMode(void); void BeginShaderMode(Shader); void EndShaderMode(void);
void BeginBlendMode(int); void EndBlendMode(void);
Vector2 GetMousePosition(void); float GetMouseWheelMove(void); 
bool IsKeyDown(int); bool IsKeyPressed(int); bool IsMouseButtonDown(int); bool IsMouseButtonPressed(int); bool IsMouseButtonReleased(int); int GetCharPressed(void);
bool IsFileDropped(void); FilePathList LoadDroppedFiles(void); void UnloadDroppedFiles(FilePathList);
void SetClipboardText(const char*); const char* GetClipboardText(void);
Shader LoadShaderFromMemory(const char*, const char*); void UnloadShader(Shader); int GetShaderLocation(Shader, const char*); void SetShaderValue(Shader, int, const void*, int);
RenderTexture2D LoadRenderTexture(int,int); void UnloadRenderTexture(RenderTexture2D);
Texture2D LoadTexture(const char*); Texture2D LoadTextureFromImage(Image); void UnloadTexture(Texture2D); void SetTextureFilter(Texture2D,int); void SetTextureWrap(Texture2D,int);
void DrawTexturePro(Texture2D, Rectangle, Rectangle, Vector2, float, Color);
Image LoadImage(const char*); void UnloadImage(Image); void ImageCrop(Image*, Rectangle); void ImageResize(Image*, int, int); bool ExportImage(Image, const char*);
Mesh GenMeshCube(float,float,float); Mesh GenMeshSphere(float,int,int); Mesh GenMeshCylinder(float,float,int);
Model LoadModelFromMesh(Mesh); Model LoadModel(const char*); void UnloadModel(Model); BoundingBox GetModelBoundingBox(Model);
void DrawModelEx(Model, Vector3, Vector3, float, Vector3, Color);
void DrawCube(Vector3,float,float,float,Color); void DrawCubeWires(Vector3,float,float,float,Color); void DrawPlane(Vector3, Vector2, Color);
void DrawLine3D(Vector3, Vector3, Color); void DrawTriangle3D(Vector3, Vector3, Vector3, Color); void DrawCircle3D(Vector3, float, Vector3, float, Color);
void DrawCylinderEx(Vector3, Vector3, float, float, int, Color);
void DrawCircle(int,int,float,Color); void DrawCircleLines(int,int,float,Color);
void DrawRectangle(int,int,int,int,Color); void DrawRectangleRec(Rectangle, Color); void DrawRectangleLines(int,int,int,int,Color); void DrawRectangleLinesEx(Rectangle, float, Color);
#define LIGHTGRAY CLITERAL(Color){ 200, 200, 200, 255 }
#define GRAY CLITERAL(Color){ 130, 130, 130, 255 }
#define DARKGRAY CLITERAL(Color){ 80, 80, 80, 255 }
#define YELLOW CLITERAL(Color){ 253, 249, 0, 255 }
#define GOLD CLITERAL(Color){ 255, 203, 0, 255 }
#define ORANGE CLITERAL(Color){ 255, 161, 0, 255 }
#define PINK CLITERAL(Color){ 255, 109, 194, 255 }
#define RED CLITERAL(Color){ 230, 41, 55, 255 }
#define MAROON CLITERAL(Color){ 190, 33, 55, 255 }
#define GREEN CLITERAL(Color){ 0, 228, 48, 255 }
#define LIME CLITERAL(Color){ 0, 158, 47, 255 }
#define DARKGREEN CLITERAL(Color){ 0, 117, 44, 255 }
#define SKYBLUE CLITERAL(Color){ 102, 191, 255, 255 }
#define BLUE CLITERAL(Color){ 0, 121, 241, 255 }
#define DARKBLUE CLITERAL(Color){ 0, 82, 172, 255 }
#define PURPLE CLITERAL(Color){ 200, 122, 255, 255 }
#define VIOLET CLITERAL(Color){ 135, 60, 190, 255 }
#define DARKPURPLE CLITERAL(Color){ 112, 31, 126, 255 }
#define BEIGE CLITERAL(Color){ 211, 176, 131, 255 }
#define BROWN CLITERAL(Color){ 127, 106, 79, 255 }
#define DARKBROWN CLITERAL(Color){ 76, 63, 47, 255 }
#define WHITE CLITERAL(Color){ 255, 255, 255, 255 }
#define BLACK CLITERAL(Color){ 0, 0, 0, 255 }
#define BLANK CLITERAL(Color){ 0, 0, 0, 0 }
#define MAGENTA CLITERAL(Color){ 255, 0, 255, 255 }
#define RAYWHITE CLITERAL(Color){ 245, 245, 245, 255 }
void DrawText(const char*, int, int, int, Color); int MeasureText(const char*, int);
Color ColorFromHSV(float, float, float);
void InitAudioDevice(void); void CloseAudioDevice(void); bool IsAudioDeviceReady(void); void SetMasterVolume(float);
Sound LoadSound(const char*); Sound LoadSoundFromWave(Wave); void UnloadSound(Sound); void PlaySound(Sound); void SetSoundVolume(Sound, float); void UnloadWave(Wave);
Music LoadMusicStream(const char*); void UnloadMusicStream(Music); void PlayMusicStream(Music); void UpdateMusicStream(Music); void SetMusicVolume(Music, float);
void* MemAlloc(unsigned);
void TraceLog(int, const char*, ...);
#endif

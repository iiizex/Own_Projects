#include "postfx.h"
#include "profile.h"
#include "rlgl.h"
#include <string.h>

static const char* FS_BRIGHT =
"#version 330\n"
"in vec2 fragTexCoord; in vec4 fragColor; uniform sampler2D texture0; uniform vec4 colDiffuse; uniform float threshold; out vec4 finalColor;\n"
"void main(){ vec3 c = texture(texture0, fragTexCoord).rgb; float m = max(c.r, max(c.g, c.b)); float k = smoothstep(threshold, threshold + 0.25, m); finalColor = vec4(c * k, 1.0); }\n";

static const char* FS_BLUR =
"#version 330\n"
"in vec2 fragTexCoord; in vec4 fragColor; uniform sampler2D texture0; uniform vec4 colDiffuse; uniform vec2 renderSize; uniform vec2 direction; out vec4 finalColor;\n"
"void main(){ const float w[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216); vec2 t = direction / renderSize;\n"
" vec3 s = texture(texture0, fragTexCoord).rgb * w[0];\n"
" for (int i = 1; i < 5; i++) { s += texture(texture0, fragTexCoord + t * float(i)).rgb * w[i]; s += texture(texture0, fragTexCoord - t * float(i)).rgb * w[i]; }\n"
" finalColor = vec4(s, 1.0); }\n";

static const char* FS_PS2 =
"#version 330\n"
"in vec2 fragTexCoord; in vec4 fragColor; uniform sampler2D texture0; uniform vec4 colDiffuse; uniform vec2 resolution; out vec4 finalColor;\n"
"float bayer(vec2 p){ int x = int(mod(p.x, 4.0)); int y = int(mod(p.y, 4.0)); int m[16] = int[16](0,8,2,10, 12,4,14,6, 3,11,1,9, 15,7,13,5); return float(m[y*4+x]) / 16.0; }\n"
"void main(){ vec3 c = texture(texture0, fragTexCoord).rgb; vec2 px = fragTexCoord * resolution;\n"
" float d = (bayer(px) - 0.5) / 28.0; c = floor((c + d) * 31.0 + 0.5) / 31.0;\n"
" vec2 uv = fragTexCoord - 0.5; c *= 1.0 - dot(uv, uv) * 0.85; c = mix(vec3(dot(c, vec3(0.3, 0.59, 0.11))), c, 0.9);\n"
" finalColor = vec4(c, 1.0); }\n";

static bool good(Shader s) { return s.id != 0 && s.id != rlGetShaderIdDefault(); }

void post_init(PostFX* p) {
    memset(p, 0, sizeof *p);
    p->bright = LoadShaderFromMemory(NULL, FS_BRIGHT); p->blur = LoadShaderFromMemory(NULL, FS_BLUR); p->ps2 = LoadShaderFromMemory(NULL, FS_PS2);
    p->ok_bloom = good(p->bright) && good(p->blur); p->ok_ps2 = good(p->ps2);
    if (p->ok_bloom) { p->loc_thr = GetShaderLocation(p->bright, "threshold"); p->loc_res = GetShaderLocation(p->blur, "renderSize"); p->loc_dir = GetShaderLocation(p->blur, "direction"); }
    if (p->ok_ps2) p->loc_ps2res = GetShaderLocation(p->ps2, "resolution");
    TraceLog(LOG_INFO, "7ABA: bloom shader %s, ps2 shader %s", p->ok_bloom ? "OK" : "FAILED (no glow)", p->ok_ps2 ? "OK" : "FAILED (plain)");
}

static void free_rt(PostFX* p) { if (p->have_rt) { UnloadRenderTexture(p->scene); UnloadRenderTexture(p->ping); UnloadRenderTexture(p->pong); p->have_rt = false; } }
void post_shutdown(PostFX* p) {
    free_rt(p);
    if (p->ok_bloom) { UnloadShader(p->bright); UnloadShader(p->blur); }
    if (p->ok_ps2) UnloadShader(p->ps2);
}

static void ensure_rt(PostFX* p, int theme, int sw, int sh) {
    int w = sw, h = sh;
    if (theme == THEME_PS2) { w = (int)(sw * 0.36f); h = (int)(sh * 0.36f); if (w < 320) w = 320; if (h < 200) h = 200; }
    if (p->have_rt && p->scene_w == w && p->scene_h == h && p->theme_rt == theme) return;
    free_rt(p);
    p->scene = LoadRenderTexture(w, h); p->ping = LoadRenderTexture(w / 2, h / 2); p->pong = LoadRenderTexture(w / 2, h / 2);
    int filt = theme == THEME_PS2 ? TEXTURE_FILTER_POINT : TEXTURE_FILTER_BILINEAR;
    SetTextureFilter(p->scene.texture, filt); SetTextureFilter(p->ping.texture, TEXTURE_FILTER_BILINEAR); SetTextureFilter(p->pong.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(p->ping.texture, TEXTURE_WRAP_CLAMP); SetTextureWrap(p->pong.texture, TEXTURE_WRAP_CLAMP);
    p->scene_w = w; p->scene_h = h; p->theme_rt = theme; p->have_rt = true;
}

void post_begin(PostFX* p, int theme, int sw, int sh) {
    ensure_rt(p, theme, sw, sh);
    BeginTextureMode(p->scene);
    ClearBackground((Color){ 3, 4, 10, 255 });
}

void post_end(PostFX* p, int theme, int sw, int sh) {
    EndTextureMode();
    int w = p->scene_w, h = p->scene_h, hw = w / 2, hh = h / 2;
    Rectangle src = { 0, 0, (float)w, -(float)h }, dst = { 0, 0, (float)sw, (float)sh }; Vector2 o = { 0, 0 };

    if (theme == THEME_PS2) {
        if (p->ok_ps2) { float res[2] = { (float)w, (float)h }; SetShaderValue(p->ps2, p->loc_ps2res, res, SHADER_UNIFORM_VEC2); BeginShaderMode(p->ps2); }
        DrawTexturePro(p->scene.texture, src, dst, o, 0, WHITE);
        if (p->ok_ps2) EndShaderMode();
        return;
    }
    if (!p->ok_bloom) { DrawTexturePro(p->scene.texture, src, dst, o, 0, WHITE); return; }

    Rectangle half_src = { 0, 0, (float)hw, -(float)hh }, half_dst = { 0, 0, (float)hw, (float)hh };
    float thr = 0.62f, res[2] = { (float)hw, (float)hh };
    SetShaderValue(p->bright, p->loc_thr, &thr, SHADER_UNIFORM_FLOAT); SetShaderValue(p->blur, p->loc_res, res, SHADER_UNIFORM_VEC2);
    BeginTextureMode(p->ping); ClearBackground(BLACK);
    BeginShaderMode(p->bright); DrawTexturePro(p->scene.texture, src, half_dst, o, 0, WHITE); EndShaderMode();
    EndTextureMode();
    for (int i = 0; i < 3; i++) {
        float dh[2] = { 1, 0 }, dv[2] = { 0, 1 };
        SetShaderValue(p->blur, p->loc_dir, dh, SHADER_UNIFORM_VEC2);
        BeginTextureMode(p->pong); ClearBackground(BLACK); BeginShaderMode(p->blur); DrawTexturePro(p->ping.texture, half_src, half_dst, o, 0, WHITE); EndShaderMode(); EndTextureMode();
        SetShaderValue(p->blur, p->loc_dir, dv, SHADER_UNIFORM_VEC2);
        BeginTextureMode(p->ping); ClearBackground(BLACK); BeginShaderMode(p->blur); DrawTexturePro(p->pong.texture, half_src, half_dst, o, 0, WHITE); EndShaderMode(); EndTextureMode();
    }
    DrawTexturePro(p->scene.texture, src, dst, o, 0, WHITE);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawTexturePro(p->ping.texture, half_src, dst, o, 0, WHITE);
    DrawTexturePro(p->ping.texture, half_src, dst, o, 0, (Color){ 255, 255, 255, 150 });
    EndBlendMode();
}

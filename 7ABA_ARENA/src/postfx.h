#ifndef POSTFX_H
#define POSTFX_H
/* 2 graphics themes:
 *   THEME_RETRO : full res + BLOOM (neon glow)
 *   THEME_PS2   : low res (PlayStation 2 style) + big pixels + dithering + 5-bit color + vignette
 * If a shader fails to compile on the GPU, the game runs without the effect (no crash). */
#include "raylib.h"
#include <stdbool.h>

typedef struct {
    Shader bright, blur, ps2; bool ok_bloom, ok_ps2;
    RenderTexture2D scene, ping, pong; bool have_rt;
    int scene_w, scene_h; int theme_rt;
    int loc_thr, loc_res, loc_dir, loc_ps2res;
} PostFX;

void post_init(PostFX* p);
void post_shutdown(PostFX* p);
void post_begin(PostFX* p, int theme, int sw, int sh);   /* start drawing the world into a texture */
void post_end(PostFX* p, int theme, int sw, int sh);     /* finish + draw the result to the screen (inside BeginDrawing) */
#endif

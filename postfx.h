#ifndef POSTFX_H
#define POSTFX_H
/* 2 themes dyal l-graphics:
 *   THEME_RETRO : full res + BLOOM (neon kay-lm3)
 *   THEME_PS2   : res s8ira (b7al PlayStation 2) + pixels kbar + dithering + 5-bit color + vignette
 * Ila shader ma-ytcompilach f GPU dyalk, l-game kay-khdem bla effet (ma-ykrsh-ch). */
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
void post_begin(PostFX* p, int theme, int sw, int sh);   /* bda rsm l-3alam f texture */
void post_end(PostFX* p, int theme, int sw, int sh);     /* kml + rsm l-natija 3la l-chacha (dakhl BeginDrawing) */
#endif

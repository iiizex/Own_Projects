#ifndef RENDER_H
#define RENDER_H
/* L-rasm 3D: l-logic ba9ya 2D (x,y) w hna kan-rsmo f 3D (x, 0, y). 1 unit 3D = 20 pixel dyal l-logic (S3 = 0.05). */
#include "raylib.h"
#include "game.h"
#include "audio.h"
#include "postfx.h"
#include "profile.h"

#define S3 0.05f
#define MAX_PART 2200
#define MAX_RINGS 24
#define MAX_FEED 6

typedef struct { Vec2 p, v; float y, vy, life, max, size, rot, vr, drag, grow; unsigned char r, g, b, kind; } Particle;
typedef struct { Vec2 p; float t, max_r; unsigned char r, g, b; } RingFx;
typedef struct { char text[120]; unsigned char r, g, b; float t; } FeedLine;

typedef struct Render {
    Camera3D cam; float fov, dist;
    Vec2 cam_target; bool cam_init; Vec2 cam_dir;
    float trauma, fov_kick, time, flash, slowmo;
    float steer_in;                              /* steering li kayt-st3ml (-1..1), l-HUD kay-rsmo */
    bool paused;
    Particle part[MAX_PART]; int part_head;
    RingFx rings[MAX_RINGS]; FeedLine feed[MAX_FEED];
    float emit_acc[MAX_BIKES], spark_acc[MAX_BIKES], fx_acc[MAX_BIKES];
    Rect view;                                   /* l-mantiqa li kat-chofha l-camera (b l-pixel dyal l-logic) */
    Rng rng;
    PostFX post;
    Model cube, sphere, cyl;
    Model bike_model; bool has_bike_model; float bike_model_scale;
    Audio* audio; Profile* prof;
} Render;

void  render_init(Render* R, Audio* audio, Profile* prof);
void  render_shutdown(Render* R);
void  render_update(Render* R, Game* g, float dt);        /* events -> fx/sons/shake, camera */
float render_time_scale(const Render* R);                  /* slow-mo mnin tmout */
float render_steer(Render* R);                             /* chase cam: mouse (centre = mstaqim) wla A/D, 7ra-ra -1..1 */
Vec2  render_aim(const Render* R, const Game* g);          /* fin kat-chir l-mouse (tilt: 3la l-ard, chase: steering) */
void  render_match(Render* R, const Game* g);              /* l-3alam 3D + post-fx (dakhl BeginDrawing) */
void  render_showroom(Render* R, int skin, float t, float shift);   /* 3D dyal l-menu/shop */
void  hud_draw(const Render* R, const Game* g);            /* HUD dyal l-match */
#endif

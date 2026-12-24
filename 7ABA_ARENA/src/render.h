#ifndef RENDER_H
#define RENDER_H
/* 3D rendering: the logic stays 2D (x,y) and is drawn here in 3D (x, 0, y). 1 3D unit = 20 logic pixels (S3 = 0.05). */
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
    float steer_in;                              /* steering in use (-1..1), drawn by the HUD */
    bool paused;
    Particle part[MAX_PART]; int part_head;
    RingFx rings[MAX_RINGS]; FeedLine feed[MAX_FEED];
    float emit_acc[MAX_BIKES], spark_acc[MAX_BIKES], fx_acc[MAX_BIKES];
    Rect view;                                   /* area visible to the camera (in logic pixels) */
    Rng rng;
    PostFX post;
    Model cube, sphere, cyl;
    Model bike_model; bool has_bike_model; float bike_model_scale;
    Audio* audio; Profile* prof;
} Render;

void  render_init(Render* R, Audio* audio, Profile* prof);
void  render_shutdown(Render* R);
void  render_update(Render* R, Game* g, float dt);        /* events -> fx/sons/shake, camera */
float render_time_scale(const Render* R);                  /* slow-mo on death */
float render_steer(Render* R);                             /* chase cam: mouse (centre = straight) or A/D, smoothed -1..1 */
Vec2  render_aim(const Render* R, const Game* g);          /* where the mouse points (tilt: on the ground, chase: steering) */
void  render_match(Render* R, const Game* g);              /* 3D world + post-fx (inside BeginDrawing) */
void  render_showroom(Render* R, int skin, float t, float shift);   /* 3D for the menu/shop */
void  hud_draw(const Render* R, const Game* g);            /* match HUD */
#endif

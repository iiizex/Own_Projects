/* ======================================================================
 *  render.c  -  3D (raylib). Ma-fih 7ta logic dyal l-l3ba.
 *  1. helpers  2. particles/fx  3. events  4. camera + shake  5. l-3alam  6. trails  7. l-moto  8. showroom
 *  L-moto kat-t-rsm mn primitives 3D (3jlat, jism, rider, accessories) b l-7ala dyal Bike:
 *    lean -> roll dyal l-moto, steer -> l-3jla l-9eddamiya, wheel_phase -> dawran l-3jlat.
 *  Camera shake: "trauma" (0..1): kat-zid f l-infijar/boost/pad w kat-n9s wa7dha. Settings: profile.shake.
 * ====================================================================== */
#include "render.h"
#include "rlgl.h"
#include "util.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef RAD2DEG
#define RAD2DEG (180.0f / PI)
#endif
enum { P_SPARK, P_SMOKE, P_DEBRIS, P_FLAME, P_GLOW, P_SNOW, P_EMBER };
#define BIKE_MODEL_YAW_OFFSET_DEG 0.0f      /* ila l-model dyalk ma-kat-chouf-ch (+X), bddl hna (90, 180, -90) */

/* ---------------- 1. helpers ---------------- */
static Vector3 W(Vec2 p, float y) { return (Vector3){ p.x * S3, y, p.y * S3 }; }
static Vector3 P3(float x, float y, float z) { return (Vector3){ x, y, z }; }
static Vector3 add3(Vector3 a, Vector3 b) { return (Vector3){ a.x + b.x, a.y + b.y, a.z + b.z }; }
static Color col(unsigned char r, unsigned char g, unsigned char b, float a) { return (Color){ r, g, b, (unsigned char)(clampf(a, 0, 1) * 255.0f) }; }
static Color C3(const unsigned char c[3], float a) { return col(c[0], c[1], c[2], a); }
static bool in_view(const Render* R, Vec2 p, float m) { return p.x > R->view.x - m && p.y > R->view.y - m && p.x < R->view.x + R->view.w + m && p.y < R->view.y + R->view.h + m; }
static bool rect_in_view(const Render* R, Rect r) { return r.x < R->view.x + R->view.w && r.x + r.w > R->view.x && r.y < R->view.y + R->view.h && r.y + r.h > R->view.y; }
static void bike_name(const Game* g, int id, char* out, size_t cap, const Profile* p) { if (id == 0) snprintf(out, cap, "%s", p->name); else snprintf(out, cap, "%s", g->bikes[id].name[0] ? g->bikes[id].name : "Bot"); }

typedef struct { Color floor, grid, grid_major, wall, wall_wire, pillar, pillar_wire; bool glow; } Palette;
static Palette palette(int theme) {
    if (theme == THEME_PS2) return (Palette){ { 34, 42, 58, 255 }, { 50, 62, 86, 255 }, { 78, 94, 124, 255 }, { 78, 92, 120, 255 }, { 150, 178, 215, 255 }, { 120, 78, 98, 255 }, { 205, 150, 175, 255 }, false };
    return (Palette){ { 6, 8, 20, 255 }, { 16, 26, 58, 255 }, { 28, 44, 96, 255 }, { 12, 16, 38, 255 }, { 0, 200, 255, 255 }, { 30, 10, 44, 255 }, { 255, 60, 210, 255 }, true };
}

/* l-modeles li kan-3tmdo 3lihom (cube/sphere/cylinder = unit) */
static void box(Render* R, Vector3 pos, Vector3 size, Color c) { DrawModelEx(R->cube, pos, (Vector3){ 0, 1, 0 }, 0, size, c); }
static void ball(Render* R, Vector3 pos, Vector3 radii, Color c) { DrawModelEx(R->sphere, pos, (Vector3){ 0, 1, 0 }, 0, radii, c); }
static void tri3(Vector3 a, Vector3 b, Vector3 c, Color k) { DrawTriangle3D(a, b, c, k); DrawTriangle3D(a, c, b, k); }

void render_init(Render* R, Audio* audio, Profile* prof) {
    memset(R, 0, sizeof *R);
    R->audio = audio; R->prof = prof; rng_seed(&R->rng, 0xBEEF1234u);
    R->cube = LoadModelFromMesh(GenMeshCube(1, 1, 1));
    R->sphere = LoadModelFromMesh(GenMeshSphere(1, 12, 12));
    R->cyl = LoadModelFromMesh(GenMeshCylinder(1, 1, 14));
    post_init(&R->post);
    R->dist = 36.0f; R->fov = 55.0f; R->cam.up = P3(0, 1, 0); R->cam.projection = CAMERA_PERSPECTIVE; R->cam.fovy = 55;
    R->cam_dir = v2(1, 0);
    if (file_exists("assets/models/bike.glb")) {                         /* l-model dyalk (ikhtiyari) */
        R->bike_model = LoadModel("assets/models/bike.glb");
        if (R->bike_model.meshCount > 0) {
            BoundingBox bb = GetModelBoundingBox(R->bike_model);
            float len = fmaxf(bb.max.x - bb.min.x, bb.max.z - bb.min.z);
            R->bike_model_scale = len > 0.0001f ? 2.4f / len : 1.0f; R->has_bike_model = true;
            TraceLog(LOG_INFO, "7ABA: loaded assets/models/bike.glb (scale %.3f)", R->bike_model_scale);
        }
    }
}
void render_shutdown(Render* R) {
    if (R->has_bike_model) UnloadModel(R->bike_model);
    UnloadModel(R->cube); UnloadModel(R->sphere); UnloadModel(R->cyl);
    post_shutdown(&R->post);
}
float render_time_scale(const Render* R) { return R->slowmo > 0 ? 0.35f : 1.0f; }

/* ---------------- 2. particles / fx ---------------- */
static void emit(Render* R, int kind, Vec2 p, float y, Vec2 v, float vy, float life, float size, unsigned char r, unsigned char g, unsigned char b, float drag, float grow, float vr) {
    Particle* q = &R->part[R->part_head]; R->part_head = (R->part_head + 1) % MAX_PART;
    q->p = p; q->y = y; q->v = v; q->vy = vy; q->life = q->max = life; q->size = size; q->r = r; q->g = g; q->b = b; q->kind = (unsigned char)kind;
    q->drag = drag; q->grow = grow; q->rot = rng_range(&R->rng, 0, 360); q->vr = vr;
}
static void add_ring(Render* R, Vec2 p, float max_r, unsigned char r, unsigned char g, unsigned char b) {
    for (int i = 0; i < MAX_RINGS; i++) if (R->rings[i].t <= 0) { R->rings[i] = (RingFx){ p, 0.0001f, max_r, r, g, b }; return; }
}
static void explosion(Render* R, Vec2 p, unsigned char cr, unsigned char cg, unsigned char cb) {
    for (int i = 0; i < 80; i++) {
        float a = rng_range(&R->rng, 0, 2 * PI), sp = rng_range(&R->rng, 120, 760), k = rng_float(&R->rng);
        emit(R, P_SPARK, p, 0.8f, v2(cosf(a) * sp, sinf(a) * sp), rng_range(&R->rng, 3, 17), rng_range(&R->rng, 0.4f, 1.0f), 1.0f,
             (unsigned char)(cr + (255 - cr) * k), (unsigned char)(cg + (255 - cg) * k), (unsigned char)(cb + (255 - cb) * k), 1.8f, 0, 0);
    }
    for (int i = 0; i < 26; i++) {
        float a = rng_range(&R->rng, 0, 2 * PI), sp = rng_range(&R->rng, 60, 420); bool team = rng_float(&R->rng) < 0.6f;
        emit(R, P_DEBRIS, p, 0.8f, v2(cosf(a) * sp, sinf(a) * sp), rng_range(&R->rng, 4, 14), rng_range(&R->rng, 0.9f, 1.7f), rng_range(&R->rng, 0.18f, 0.5f),
             team ? cr : 40, team ? cg : 44, team ? cb : 60, 1.4f, 0, rng_range(&R->rng, -520, 520));
    }
    for (int i = 0; i < 16; i++) {
        float a = rng_range(&R->rng, 0, 2 * PI), sp = rng_range(&R->rng, 10, 110);
        emit(R, P_SMOKE, p, 1.0f, v2(cosf(a) * sp, sinf(a) * sp), rng_range(&R->rng, 1, 4), rng_range(&R->rng, 1.0f, 1.8f), rng_range(&R->rng, 0.5f, 0.9f), 70, 74, 90, 1.5f, 1.2f, 0);
    }
    emit(R, P_GLOW, p, 1.0f, v2(0, 0), 0, 0.30f, 7.0f, cr, cg, cb, 0, -12, 0);
    add_ring(R, p, 300, cr, cg, cb); add_ring(R, p, 170, 255, 255, 255);
}
static void feed_add(Render* R, const char* text, unsigned char r, unsigned char g, unsigned char b) {
    memmove(&R->feed[1], &R->feed[0], sizeof(FeedLine) * (MAX_FEED - 1));
    snprintf(R->feed[0].text, sizeof R->feed[0].text, "%s", text); R->feed[0].r = r; R->feed[0].g = g; R->feed[0].b = b; R->feed[0].t = 5.0f;
}
static void shake(Render* R, float t) { if (t > R->trauma) R->trauma = t; }

static void update_particles(Render* R, float dt) {
    for (int i = 0; i < MAX_PART; i++) {
        Particle* q = &R->part[i]; if (q->life <= 0) continue;
        q->life -= dt; q->p.x += q->v.x * dt; q->p.y += q->v.y * dt; q->y += q->vy * dt;
        float k = expf(-q->drag * dt); q->v.x *= k; q->v.y *= k; q->size += q->grow * dt; q->rot += q->vr * dt;
        if (q->kind == P_SPARK || q->kind == P_DEBRIS) { q->vy -= 22.0f * dt; if (q->y < 0.06f) { q->y = 0.06f; q->vy = -q->vy * 0.35f; q->v.x *= 0.7f; q->v.y *= 0.7f; } }
        if (q->size < 0.03f) q->size = 0.03f;
    }
    for (int i = 0; i < MAX_RINGS; i++) if (R->rings[i].t > 0) { R->rings[i].t += dt; if (R->rings[i].t > 0.7f) R->rings[i].t = 0; }
}

static Vec2 loc2(const Bike* b, float lx, float ly) { float c = cosf(b->angle), s = sinf(b->angle); return v2(b->pos.x + lx * c - ly * s, b->pos.y + lx * s + ly * c); }

static void emit_bike_fx(Render* R, const Game* g, float dt) {
    for (int i = 0; i < g->n_bikes; i++) {
        const Bike* b = &g->bikes[i]; if (!b->alive || g->state == ST_COUNTDOWN) continue;
        const Skin* sk = skin_get(b->skin); Vec2 f = v2_dir(b->angle), sidev = v2(-f.y, f.x);
        R->emit_acc[i] += dt * (b->boosting ? 80.0f : 22.0f);
        while (R->emit_acc[i] >= 1.0f) {
            R->emit_acc[i] -= 1.0f; Vec2 p = loc2(b, -22, rng_range(&R->rng, -2, 2));
            if (b->boosting) { float k = rng_float(&R->rng);
                emit(R, P_FLAME, p, 0.7f, v2_scale(f, -rng_range(&R->rng, 260, 420)), rng_range(&R->rng, -0.5f, 0.5f), rng_range(&R->rng, 0.14f, 0.30f), rng_range(&R->rng, 0.25f, 0.45f), 255, (unsigned char)(120 + 120 * k), (unsigned char)(30 + 120 * k), 3.0f, -1.0f, 0);
            } else emit(R, P_SMOKE, p, 0.6f, v2_add(v2_scale(f, -rng_range(&R->rng, 30, 80)), v2_scale(sidev, rng_range(&R->rng, -25, 25))), 0.8f, rng_range(&R->rng, 0.5f, 0.9f), rng_range(&R->rng, 0.16f, 0.26f), 120, 135, 165, 2.0f, 0.5f, 0);
        }
        if (fabsf(b->lean) > 0.62f && b->speed > 150.0f) {
            R->spark_acc[i] += dt * 70.0f; float side = b->lean > 0 ? -1.0f : 1.0f;
            while (R->spark_acc[i] >= 1.0f) { R->spark_acc[i] -= 1.0f;
                emit(R, P_SPARK, loc2(b, -16, side * 6.0f), 0.2f, v2_add(v2_scale(f, -rng_range(&R->rng, 90, 260)), v2_scale(sidev, side * rng_range(&R->rng, 40, 200))), rng_range(&R->rng, 1, 4), rng_range(&R->rng, 0.15f, 0.40f), 1, 255, 205, 90, 3.0f, 0, 0); }
        }
        if (sk->fx != FX_NONE) {                                                   /* particles dyal l-style */
            R->fx_acc[i] += dt * (sk->fx == FX_SNOW ? 38.0f : 26.0f);
            while (R->fx_acc[i] >= 1.0f) { R->fx_acc[i] -= 1.0f;
                float a = rng_range(&R->rng, 0, 2 * PI), rr = rng_range(&R->rng, 10, 70); Vec2 p = v2(b->pos.x + cosf(a) * rr, b->pos.y + sinf(a) * rr);
                if (sk->fx == FX_SNOW)        emit(R, P_SNOW, p, rng_range(&R->rng, 2.0f, 3.4f), v2(rng_range(&R->rng, -12, 12), rng_range(&R->rng, -12, 12)), -rng_range(&R->rng, 1.2f, 2.2f), 1.5f, 0.11f, 255, 255, 255, 0, 0, 0);
                else if (sk->fx == FX_EMBERS) emit(R, P_EMBER, p, 0.4f, v2(rng_range(&R->rng, -20, 20), rng_range(&R->rng, -20, 20)), rng_range(&R->rng, 1.5f, 3.2f), 1.1f, 0.10f, sk->glow[0], sk->glow[1], sk->glow[2], 0, -0.05f, 0);
                else                          emit(R, P_EMBER, p, rng_range(&R->rng, 0.5f, 2.5f), v2(0, 0), rng_range(&R->rng, 0.2f, 0.8f), 0.9f, 0.12f, 255, 245, 190, 0, 0, 0);
            }
        }
    }
}

/* ---------------- 3. events -> fx + sons + shake ---------------- */
static void handle_events(Render* R, Game* g) {
    GameEvent e;
    while (game_pop_event(g, &e)) {
        const Bike* who = (e.who >= 0 && e.who < g->n_bikes) ? &g->bikes[e.who] : NULL;
        float cam_d = v2_dist(e.pos, R->cam_target), vol = clampf(1.0f - cam_d / 2200.0f, 0.1f, 1.0f);
        switch (e.type) {
        case GE_GO: audio_play(R->audio, SFX_GO, 0.8f); audio_voice(R->audio, VO_GO, 0.0f); add_ring(R, g->bikes[0].pos, 180, 255, 230, 80); R->flash = 0.25f; shake(R, 0.3f); break;
        case GE_DEATH: {
            if (!who) break;
            explosion(R, e.pos, who->cr, who->cg, who->cb);
            shake(R, e.who == 0 ? 1.0f : 0.75f * clampf(1.0f - cam_d / 1600.0f, 0.0f, 1.0f));
            if (e.who == 0) { R->slowmo = 0.9f; R->flash = 0.35f; audio_voice(R->audio, VO_DEAD, 0.45f); }
            audio_play(R->audio, SFX_CRASH, vol);
            char vn[24], kn[24], line[110]; bike_name(g, e.who, vn, sizeof vn, R->prof);
            if (e.cause == CAUSE_TRAIL) { bike_name(g, e.other, kn, sizeof kn, R->prof); snprintf(line, sizeof line, "%s ran into %s's trail", vn, kn); }
            else if (e.cause == CAUSE_SELF) snprintf(line, sizeof line, "%s hit their own trail", vn);
            else if (e.cause == CAUSE_ZONE) snprintf(line, sizeof line, "%s was caught by the zone", vn);
            else snprintf(line, sizeof line, "%s hit a wall", vn);
            feed_add(R, line, who->cr, who->cg, who->cb);
        } break;
        case GE_PAD:
            add_ring(R, e.pos, 130, 255, 170, 0);
            for (int i = 0; i < 24; i++) { float a = rng_range(&R->rng, 0, 2 * PI), sp = rng_range(&R->rng, 80, 360); emit(R, P_SPARK, e.pos, 0.5f, v2(cosf(a) * sp, sinf(a) * sp), rng_range(&R->rng, 2, 7), rng_range(&R->rng, 0.3f, 0.7f), 1, 255, 190, 40, 2.5f, 0, 0); }
            if (e.who == 0) { audio_play(R->audio, SFX_PAD, 0.7f); shake(R, 0.35f); R->fov_kick = 9.0f; }
            break;
        case GE_BOOST: if (who) add_ring(R, who->pos, 90, who->cr, who->cg, who->cb); if (e.who == 0) { audio_play(R->audio, SFX_BOOST, 0.7f); shake(R, 0.3f); R->fov_kick = 8.0f; } break;
        case GE_COIN:
            add_ring(R, e.pos, 80, 255, 215, 0);
            for (int i = 0; i < 14; i++) { float a = rng_range(&R->rng, 0, 2 * PI), sp = rng_range(&R->rng, 60, 260); emit(R, P_EMBER, e.pos, 1.2f, v2(cosf(a) * sp, sinf(a) * sp), rng_range(&R->rng, 1, 5), 0.6f, 0.14f, 255, 220, 60, 2.0f, 0, 0); }
            audio_play(R->audio, SFX_COIN, 0.8f); shake(R, 0.08f);
            break;
        case GE_DEREZ:
            if (who) for (int k = 0; k < who->tr_n; k += 7) { Vec2 p = bike_trail_at(who, k)->p; if (!in_view(R, p, 200)) continue;
                emit(R, P_SPARK, p, 0.6f, v2(rng_range(&R->rng, -90, 90), rng_range(&R->rng, -90, 90)), rng_range(&R->rng, 0.5f, 3), rng_range(&R->rng, 0.3f, 0.8f), 1, who->cr, who->cg, who->cb, 2.0f, 0, 0); }
            break;
        case GE_OVER: audio_play(R->audio, e.cause == RES_WIN ? SFX_WIN : SFX_LOSE, 0.9f); if (e.cause == RES_WIN) audio_voice(R->audio, VO_WON, 0.6f); else if (e.cause == RES_DRAW) audio_voice(R->audio, VO_DRAW, 0.6f); break;
        default: break;
        }
    }
}

/* ---------------- 4. camera + shake ---------------- */
static void set_view_rect(Render* R) {                                         /* ch7al mn l-3alam kat-chouf (kbira b chwiya, l-culling) */
    float rad = (R->prof->cam_mode == CAM_CHASE ? 2600.0f : (R->cam.position.y / S3) * 1.5f + 900.0f);
    R->view = (Rect){ R->cam_target.x - rad, R->cam_target.y - rad, rad * 2, rad * 2 };
}

void render_update(Render* R, Game* g, float dt) {
    R->time += dt;
    R->trauma = fmaxf(0.0f, R->trauma - dt * 1.25f);
    if (R->slowmo > 0) R->slowmo -= dt;
    if (R->flash > 0) R->flash -= dt;
    R->fov_kick = fmaxf(0.0f, R->fov_kick - dt * 28.0f);
    for (int i = 0; i < MAX_FEED; i++) if (R->feed[i].t > 0) R->feed[i].t -= dt;
    handle_events(R, g);
    { const Bike* pb = &g->bikes[0]; audio_engine(R->audio, !R->paused && g->state != ST_OVER && pb->alive, pb->speed / BIKE_SPEED, pb->boosting && g->state == ST_PLAY); }
    if (!R->paused) { emit_bike_fx(R, g, dt); update_particles(R, dt); }

    const Bike* fb = &g->bikes[0];
    if (!fb->alive) { float best = 1e30f; for (int i = 1; i < g->n_bikes; i++) if (g->bikes[i].alive) { float d = v2_dist(g->bikes[i].pos, fb->pos); if (d < best) { best = d; fb = &g->bikes[i]; } } }

    /* shake mostamer: boost, drift, w "khtar" (l-7ayt qrib) */
    if (g->state == ST_PLAY && fb->alive && fb->human) {
        if (fb->boosting) shake(R, 0.22f);
        if (fabsf(fb->lean) > 0.85f && fb->speed > 200.0f) shake(R, 0.12f);
        Vec2 ahead = v2_add(fb->pos, v2_scale(v2_dir(fb->angle), 105.0f));
        if (fb->speed > 200.0f && grid_blocked(&g->grid, ahead, 0, 1) != HIT_NONE) shake(R, 0.20f);
    }

    Vec2 want = fb->alive ? v2_add(fb->pos, v2_scale(v2_dir(fb->angle), fb->speed * 0.18f)) : fb->pos;
    if (!R->cam_init) { R->cam_target = want; R->cam_dir = v2_dir(fb->angle); R->cam_init = true; }
    float k = 1.0f - expf(-7.0f * dt);
    R->cam_target = v2(lerpf(R->cam_target.x, want.x, k), lerpf(R->cam_target.y, want.y, k));
    float kd = 1.0f - expf(-(R->prof->cam_mode == CAM_CHASE ? 6.5f : 4.5f) * dt); Vec2 fd = v2_dir(fb->angle);
    R->cam_dir = v2(lerpf(R->cam_dir.x, fd.x, kd), lerpf(R->cam_dir.y, fd.y, kd));
    float dl = v2_len(R->cam_dir); if (dl < 0.1f) R->cam_dir = fd; else R->cam_dir = v2_scale(R->cam_dir, 1.0f / dl);

    float wheel = GetMouseWheelMove();
    if (wheel != 0) R->dist = clampf(R->dist * (1.0f - wheel * 0.07f), 14.0f, 80.0f);

    bool boosting = fb->boosting; Vector3 tgt = W(R->cam_target, 0.6f), pos, look;
    if (R->prof->cam_mode == CAM_CHASE) {
        Vector3 h = P3(R->cam_dir.x, 0, R->cam_dir.y);
        pos = P3(tgt.x - h.x * (boosting ? 11.5f : 9.5f), 4.6f, tgt.z - h.z * (boosting ? 11.5f : 9.5f)); look = P3(tgt.x + h.x * 9.0f, 0.9f, tgt.z + h.z * 9.0f);
        R->fov = lerpf(R->fov, 68.0f + (boosting ? 8.0f : 0.0f), 1.0f - expf(-6.0f * dt));
    } else {
        float d = R->dist * (boosting ? 1.12f : 1.0f) * (g->state == ST_COUNTDOWN ? 0.88f : 1.0f), pitch = 58.0f * PI / 180.0f;
        pos = P3(tgt.x, d * sinf(pitch), tgt.z + d * cosf(pitch)); look = tgt;
        R->fov = lerpf(R->fov, 52.0f + (boosting ? 6.0f : 0.0f), 1.0f - expf(-6.0f * dt));
    }
    float t2 = R->trauma * R->trauma * R->prof->shake, roll = 0;
    if (t2 > 0.0001f) {                                                          /* l-shake */
        pos.x += rng_range(&R->rng, -1, 1) * 0.9f * t2; pos.y += rng_range(&R->rng, -1, 1) * 0.6f * t2; pos.z += rng_range(&R->rng, -1, 1) * 0.9f * t2;
        look.x += rng_range(&R->rng, -1, 1) * 0.5f * t2; look.z += rng_range(&R->rng, -1, 1) * 0.5f * t2;
        roll = rng_range(&R->rng, -1, 1) * 0.07f * t2;
    }
    if (R->prof->cam_mode == CAM_CHASE && fb->alive) roll += fb->lean * 0.045f;          /* l-camera kat-mayl m3a l-moto */
    R->cam.position = pos; R->cam.target = look; R->cam.up = P3(sinf(roll), cosf(roll), 0); R->cam.fovy = R->fov + R->fov_kick;
    set_view_rect(R);
}

/* Chase cam: steering analog. L-mouse 7ol l-markaz dyal l-chacha: 3la 9dd ma-b3dti, 3la 9dd ma-dwwrti (mstqill 3la FPS).
   Deadzone sghira f l-wst, w manique (courbe) bach l-7rakat s8ar ykounou d9a9. A/D wla les flèches = dawran kamel. */
float render_steer(Render* R) {
    float sw = (float)GetScreenWidth(); float nx = (GetMousePosition().x / (sw > 1 ? sw : 1) - 0.5f) * 2.0f;   /* -1..1 */
    float dz = 0.05f, a = fabsf(nx), s = 0.0f;
    if (a > dz) { s = clampf((a - dz) / 0.40f, 0.0f, 1.0f); s = powf(s, 1.35f); if (nx < 0) s = -s; }     /* kamel mn 45% mn l-wst l-7afa */
    float key = (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT) ? 1.0f : 0.0f) - (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT) ? 1.0f : 0.0f);
    if (key != 0.0f) s = key;
    R->steer_in = lerpf(R->steer_in, s, 0.35f);
    return s;
}

Vec2 render_aim(const Render* R, const Game* g) {
    const Bike* me = &g->bikes[0];
    if (R->prof->cam_mode == CAM_CHASE) {                                         /* l-mouse = "volant": l-ysar/l-ymin */
        float nx = (GetMousePosition().x / (float)GetScreenWidth() - 0.5f) * 2.0f;
        return v2_add(me->pos, v2_scale(v2_dir(me->angle + clampf(nx * 1.5f, -1.5f, 1.5f)), 600.0f));
    }
    /* l-mouse = fin f l-ard: n7sbo l-chi3a3 (ray) mn l-camera b rasna (perspective), bla ma-n3tmdo 3la function dyal raylib
       (smitha tbddlat bin versions: GetMouseRay -> GetScreenToWorldRay) */
    float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight(); Vector2 m = GetMousePosition();
    Vector3 pos = R->cam.position, up = R->cam.up;
    Vector3 f = { R->cam.target.x - pos.x, R->cam.target.y - pos.y, R->cam.target.z - pos.z };
    float fl = sqrtf(f.x * f.x + f.y * f.y + f.z * f.z); if (fl < 1e-6f) return me->pos;
    f.x /= fl; f.y /= fl; f.z /= fl;
    Vector3 r = { f.y * up.z - f.z * up.y, f.z * up.x - f.x * up.z, f.x * up.y - f.y * up.x };       /* right = f x up */
    float rl = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z); if (rl < 1e-6f) return me->pos;
    r.x /= rl; r.y /= rl; r.z /= rl;
    Vector3 u = { r.y * f.z - r.z * f.y, r.z * f.x - r.x * f.z, r.x * f.y - r.y * f.x };               /* up' = right x f */
    float th = tanf(R->cam.fovy * 0.5f * PI / 180.0f), nx = 2.0f * m.x / sw - 1.0f, ny = 1.0f - 2.0f * m.y / sh;
    float k1 = nx * th * (sw / sh), k2 = ny * th;
    Vector3 d = { f.x + r.x * k1 + u.x * k2, f.y + r.y * k1 + u.y * k2, f.z + r.z * k1 + u.z * k2 };
    if (d.y > -1e-5f) return v2_add(me->pos, v2_dir(me->angle));                                       /* l-chi3a3 ma-kay-nzlch l-l-ard */
    float t = -pos.y / d.y;
    return v2((pos.x + d.x * t) / S3, (pos.z + d.z * t) / S3);
}

/* ---------------- 5. l-3alam ---------------- */
static void draw_floor_grid(Render* R, float w, float h, Palette pal) {
    DrawPlane(P3(w * S3 * 0.5f, 0, h * S3 * 0.5f), (Vector2){ w * S3, h * S3 }, pal.floor);
    float cx = R->cam_target.x, cy = R->cam_target.y, ext = 2300.0f;
    int x0 = (int)floorf((cx - ext) / TILE), x1 = (int)ceilf((cx + ext) / TILE), y0 = (int)floorf((cy - ext) / TILE), y1 = (int)ceilf((cy + ext) / TILE);
    int mx = (int)(w / TILE), my = (int)(h / TILE);
    for (int x = x0 < 0 ? 0 : x0; x <= x1 && x <= mx; x++) DrawLine3D(P3(x * TILE * S3, 0.01f, 0), P3(x * TILE * S3, 0.01f, h * S3), x % 5 == 0 ? pal.grid_major : pal.grid);
    for (int y = y0 < 0 ? 0 : y0; y <= y1 && y <= my; y++) DrawLine3D(P3(0, 0.01f, y * TILE * S3), P3(w * S3, 0.01f, y * TILE * S3), y % 5 == 0 ? pal.grid_major : pal.grid);
}

static void draw_walls(Render* R, const Game* g, Palette pal) {
    for (int i = 0; i < g->map.n_walls; i++) {
        const WallRect* w = &g->map.walls[i]; if (!rect_in_view(R, w->r)) continue;
        float h = w->kind == 0 ? 3.4f : 2.6f; Vector3 c = P3((w->r.x + w->r.w * 0.5f) * S3, h * 0.5f, (w->r.y + w->r.h * 0.5f) * S3);
        float sx = w->r.w * S3, sz = w->r.h * S3;
        DrawCube(c, sx, h, sz, w->kind == 0 ? pal.wall : pal.pillar);
        DrawCubeWires(c, sx, h, sz, w->kind == 0 ? pal.wall_wire : pal.pillar_wire);
        if (pal.glow) DrawCubeWires(P3(c.x, c.y, c.z), sx + 0.12f, h + 0.12f, sz + 0.12f, col(w->kind == 0 ? 0 : 255, w->kind == 0 ? 200 : 60, w->kind == 0 ? 255 : 210, 0.35f));
    }
}

static void draw_pads(Render* R, const Game* g) {
    for (int i = 0; i < g->map.n_pads; i++) {
        Vec2 c = g->map.pads[i]; if (!in_view(R, c, 200)) continue;
        bool ready = g->pad_cd[i] <= 0; Vector3 p = W(c, 0);
        DrawCylinderEx(P3(p.x, 0.02f, p.z), P3(p.x, 0.16f, p.z), 2.3f, 2.3f, 20, ready ? col(70, 40, 0, 1) : col(30, 24, 18, 1));
        DrawCylinderEx(P3(p.x, 0.17f, p.z), P3(p.x, 0.19f, p.z), 2.1f, 2.1f, 20, ready ? col(255, 150, 0, 0.5f + 0.3f * sinf(R->time * 5 + (float)i)) : col(90, 70, 40, 1));
        for (int k = 0; k < 3; k++) {
            float a = R->time * (ready ? 2.2f : 0.4f) + (float)k * 2.0944f;
            Vector3 tip = P3(p.x + cosf(a) * 1.7f, 0.25f, p.z + sinf(a) * 1.7f), l = P3(p.x + cosf(a + 0.5f) * 0.7f, 0.25f, p.z + sinf(a + 0.5f) * 0.7f), r = P3(p.x + cosf(a - 0.5f) * 0.7f, 0.25f, p.z + sinf(a - 0.5f) * 0.7f);
            tri3(tip, l, r, ready ? col(255, 200, 40, 1) : col(120, 100, 60, 1));
        }
    }
}

static void draw_coins(Render* R, const Game* g) {
    for (int i = 0; i < MAX_COINS; i++) {
        if (!g->coins[i].active || !in_view(R, g->coins[i].pos, 300)) continue;
        Vector3 p = W(g->coins[i].pos, 1.7f + 0.25f * sinf(R->time * 3.0f + (float)i));
        rlPushMatrix(); rlTranslatef(p.x, p.y, p.z); rlRotatef(R->time * 160.0f + (float)i * 40.0f, 0, 1, 0); rlRotatef(90, 1, 0, 0);
        DrawModelEx(R->cyl, P3(0, 0, -0.1f), P3(0, 1, 0), 0, P3(0.85f, 0.2f, 0.85f), col(255, 205, 40, 1));          /* l-qors */
        DrawModelEx(R->cyl, P3(0, 0, -0.13f), P3(0, 1, 0), 0, P3(0.62f, 0.26f, 0.62f), col(255, 235, 140, 1));      /* l-wsT */
        rlPopMatrix();
        BeginBlendMode(BLEND_ADDITIVE); rlDisableDepthMask();
        ball(R, p, P3(1.5f, 1.5f, 1.5f), col(255, 200, 40, 0.16f));
        DrawCylinderEx(P3(p.x, 0, p.z), P3(p.x, 10.0f, p.z), 0.12f, 0.06f, 6, col(255, 210, 60, 0.35f));              /* chi3a3 bach t-chouf l-coin mn b3id */
        rlEnableDepthMask(); EndBlendMode();
    }
}

static void draw_zone(Render* R, const Game* g) {
    if (!g->zone_active) return;
    const Map* m = &g->map; Rect z = g->zone; float pa = 0.20f + 0.08f * sinf(R->time * 5.0f);
    rlDisableDepthMask();
    Color red = col(255, 40, 60, pa);
    DrawPlane(P3(m->w * S3 * 0.5f, 0.03f, z.y * S3 * 0.5f), (Vector2){ m->w * S3, z.y * S3 }, red);
    DrawPlane(P3(m->w * S3 * 0.5f, 0.03f, (z.y + z.h + m->h) * S3 * 0.5f), (Vector2){ m->w * S3, (m->h - z.y - z.h) * S3 }, red);
    DrawPlane(P3(z.x * S3 * 0.5f, 0.03f, (z.y + z.h * 0.5f) * S3), (Vector2){ z.x * S3, z.h * S3 }, red);
    DrawPlane(P3((z.x + z.w + m->w) * S3 * 0.5f, 0.03f, (z.y + z.h * 0.5f) * S3), (Vector2){ (m->w - z.x - z.w) * S3, z.h * S3 }, red);
    Color wall = col(255, 60, 70, 0.22f + 0.12f * sinf(R->time * 6.0f));
    DrawCube(P3((z.x + z.w * 0.5f) * S3, 5.0f, z.y * S3), z.w * S3, 10.0f, 0.3f, wall);
    DrawCube(P3((z.x + z.w * 0.5f) * S3, 5.0f, (z.y + z.h) * S3), z.w * S3, 10.0f, 0.3f, wall);
    DrawCube(P3(z.x * S3, 5.0f, (z.y + z.h * 0.5f) * S3), 0.3f, 10.0f, z.h * S3, wall);
    DrawCube(P3((z.x + z.w) * S3, 5.0f, (z.y + z.h * 0.5f) * S3), 0.3f, 10.0f, z.h * S3, wall);
    rlEnableDepthMask();
}

/* ---------------- 6. trails (7yout dyal d-daw) ---------------- */
static Color trail_color(const Skin* sk, int idx, int total, float time) {
    switch (sk->trail) {
    case TR_STRIPES:  return ((idx / 7) & 1) ? C3(sk->trail2, 1) : C3(sk->glow, 1);
    case TR_GRADIENT: { float k = total > 1 ? (float)idx / (float)(total - 1) : 0; return col((unsigned char)lerpf(sk->trail2[0], sk->glow[0], k), (unsigned char)lerpf(sk->trail2[1], sk->glow[1], k), (unsigned char)lerpf(sk->trail2[2], sk->glow[2], k), 1); }
    case TR_RAINBOW:  return ColorFromHSV(fmodf((float)idx * 3.0f + time * 70.0f, 360.0f), 0.75f, 1.0f);
    default:          return C3(sk->glow, 1);
    }
}

static void draw_trails(Render* R, const Game* g, bool glow_pass) {
    for (int i = 0; i < g->n_bikes; i++) {
        const Bike* b = &g->bikes[i]; const Skin* sk = skin_get(b->skin); float fade_dead = 1.0f;
#if DEREZ_ON_DEATH
        if (!b->alive) fade_dead = 1.0f - clampf((g->now - b->death_time - DEREZ_DELAY) / 0.8f, 0.0f, 1.0f);
#endif
        if (fade_dead <= 0.0f || b->tr_n < 2) continue;
        for (int k = 1; k < b->tr_n; k++) {
            const TrailPt* a = bike_trail_at(b, k - 1); const TrailPt* c = bike_trail_at(b, k);
            if (!in_view(R, c->p, 80) || v2_dist(a->p, c->p) > 80.0f) continue;
            float age = g->now - c->t, f = TRAIL_LIFETIME > 0 ? clampf((TRAIL_LIFETIME - age) / 3.0f, 0.0f, 1.0f) : 1.0f; f *= fade_dead; if (f < 0.02f) continue;
            float h = c->w > 5.0f ? 2.1f : 1.5f; Color tc = trail_color(sk, k, b->tr_n, R->time);
            Vector3 A0 = W(a->p, 0.03f), B0 = W(c->p, 0.03f), A1 = W(a->p, h), B1 = W(c->p, h);
            if (glow_pass) { float hh = h * 1.7f; Vector3 GA = W(a->p, hh), GB = W(c->p, hh); tri3(A0, B0, GB, col(tc.r, tc.g, tc.b, 0.10f * f)); tri3(A0, GB, GA, col(tc.r, tc.g, tc.b, 0.10f * f)); }
            else {
                tri3(A0, B0, B1, col(tc.r, tc.g, tc.b, 0.78f * f)); tri3(A0, B1, A1, col(tc.r, tc.g, tc.b, 0.78f * f));
                DrawLine3D(A1, B1, col(255, 255, 255, (age < 0.6f ? 1.0f : 0.55f) * f));                   /* l-7ouf l-fo9ani l-lami3 */
            }
        }
    }
}

static void draw_particles(Render* R, bool additive) {
    for (int i = 0; i < MAX_PART; i++) {
        const Particle* q = &R->part[i]; if (q->life <= 0) continue;
        bool is_add = q->kind == P_SPARK || q->kind == P_FLAME || q->kind == P_GLOW || q->kind == P_EMBER;
        if (is_add != additive || !in_view(R, q->p, 60)) continue;
        float a = q->life / q->max; Vector3 p = W(q->p, q->y);
        switch (q->kind) {
        case P_SPARK: DrawLine3D(p, P3(p.x - q->v.x * S3 * 0.035f, p.y - q->vy * 0.035f, p.z - q->v.y * S3 * 0.035f), col(q->r, q->g, q->b, a)); break;
        case P_FLAME: case P_GLOW: ball(R, p, P3(q->size, q->size, q->size), col(q->r, q->g, q->b, (q->kind == P_GLOW ? 0.35f : 0.85f) * a)); break;
        case P_EMBER: box(R, p, P3(q->size, q->size, q->size), col(q->r, q->g, q->b, a * (0.6f + 0.4f * sinf((float)i + R->time * 20.0f)))); break;
        case P_SMOKE: box(R, p, P3(q->size, q->size, q->size), col(q->r, q->g, q->b, 0.32f * a)); break;
        case P_SNOW:  box(R, p, P3(q->size, q->size, q->size), col(255, 255, 255, 0.9f)); break;
        case P_DEBRIS: DrawModelEx(R->cube, p, P3(1, 1, 0.3f), q->rot, P3(q->size, q->size * 0.55f, q->size), col(q->r, q->g, q->b, fminf(1.0f, a * 2.0f))); break;
        }
    }
}

/* ---------------- 7. l-moto ---------------- */
static void wheel(Render* R, Vector3 c, float r, float w, float phase_deg, Color tire, Color rim) {
    DrawModelEx(R->cyl, P3(c.x, c.y, c.z - w * 0.5f), P3(1, 0, 0), 90, P3(r, w, r), tire);
    DrawModelEx(R->cyl, P3(c.x, c.y, c.z - w * 0.6f), P3(1, 0, 0), 90, P3(r * 0.6f, w * 1.2f, r * 0.6f), rim);
    rlPushMatrix(); rlTranslatef(c.x, c.y, c.z); rlRotatef(phase_deg, 0, 0, 1);                       /* l-3alama kat-dour => l-3jla kat-dour */
    box(R, P3(r * 0.62f, 0, 0), P3(r * 0.5f, r * 0.16f, w * 1.3f), col(240, 240, 255, 1));
    rlPopMatrix();
}

static void draw_accessory(Render* R, const Skin* sk, Vector3 H, float lz, float t) {
    Color gold = col(255, 205, 50, 1), white = col(255, 255, 255, 1), red = col(220, 30, 40, 1);
    switch (sk->accessory) {
    case ACC_SANTA_HAT:
        DrawCylinderEx(add3(H, P3(0, 0.16f, 0)), add3(H, P3(0, 0.26f, 0)), 0.27f, 0.27f, 10, white);
        DrawCylinderEx(add3(H, P3(0, 0.22f, 0)), add3(H, P3(-0.32f, 0.85f, 0.10f)), 0.25f, 0.0f, 10, red);
        ball(R, add3(H, P3(-0.34f, 0.86f, 0.10f)), P3(0.10f, 0.10f, 0.10f), white); break;
    case ACC_ANTLERS:
        for (int s = -1; s <= 1; s += 2) { Color br = col(120, 80, 40, 1); float z = (float)s;
            DrawCylinderEx(add3(H, P3(0, 0.18f, z * 0.14f)), add3(H, P3(-0.10f, 0.85f, z * 0.42f)), 0.055f, 0.03f, 6, br);
            DrawCylinderEx(add3(H, P3(-0.04f, 0.5f, z * 0.28f)), add3(H, P3(0.22f, 0.82f, z * 0.38f)), 0.04f, 0.02f, 6, br); }
        ball(R, add3(H, P3(0.27f, -0.03f, 0)), P3(0.07f, 0.07f, 0.07f), col(255, 40, 40, 1)); break;
    case ACC_PUMPKIN:
        ball(R, H, P3(0.36f, 0.31f, 0.36f), col(255, 120, 0, 1));
        DrawCylinderEx(add3(H, P3(0, 0.27f, 0)), add3(H, P3(0, 0.46f, 0)), 0.06f, 0.05f, 6, col(40, 140, 40, 1));
        ball(R, add3(H, P3(0.32f, 0.05f, 0.12f)), P3(0.05f, 0.07f, 0.05f), col(20, 10, 0, 1)); ball(R, add3(H, P3(0.32f, 0.05f, -0.12f)), P3(0.05f, 0.07f, 0.05f), col(20, 10, 0, 1));
        box(R, add3(H, P3(0.34f, -0.1f, 0)), P3(0.04f, 0.06f, 0.2f), col(20, 10, 0, 1)); break;
    case ACC_BAT_WINGS:
        for (int s = -1; s <= 1; s += 2) { float z = (float)s, flap = sinf(t * 9.0f) * 0.28f;
            Vector3 r1 = P3(-0.3f, 1.4f, lz), r2 = P3(-0.3f, 0.85f, lz), tip = P3(-0.9f, 1.75f + flap, lz + z * 1.7f), mid = P3(-0.55f, 0.9f, lz + z * 1.0f);
            tri3(r1, r2, tip, col(55, 10, 75, 1)); tri3(r2, mid, tip, col(40, 6, 60, 1)); } break;
    case ACC_HORNS:
        for (int s = -1; s <= 1; s += 2) DrawCylinderEx(add3(H, P3(0, 0.16f, (float)s * 0.13f)), add3(H, P3(0.12f, 0.62f, (float)s * 0.22f)), 0.075f, 0.0f, 8, red);
        break;
    case ACC_CROWN:
        DrawCylinderEx(add3(H, P3(0, 0.2f, 0)), add3(H, P3(0, 0.32f, 0)), 0.25f, 0.25f, 12, gold);
        for (int k = 0; k < 5; k++) { float a = (float)k * 1.2566f; Vector3 b0 = add3(H, P3(cosf(a) * 0.22f, 0.32f, sinf(a) * 0.22f)); DrawCylinderEx(b0, add3(b0, P3(0, 0.2f, 0)), 0.06f, 0.0f, 6, gold); } break;
    case ACC_HALO:
        DrawCircle3D(add3(H, P3(0, 0.5f, 0)), 0.30f, P3(1, 0, 0), 90, gold); DrawCircle3D(add3(H, P3(0, 0.5f, 0)), 0.27f, P3(1, 0, 0), 90, gold); DrawCircle3D(add3(H, P3(0, 0.5f, 0)), 0.33f, P3(1, 0, 0), 90, col(255, 240, 150, 0.7f)); break;
    default: break;
    }
}

static void draw_bike3d(Render* R, const Bike* b, float t, bool glow_fx) {
    const Skin* sk = skin_get(b->skin);
    Color body = C3(sk->body, 1), accent = C3(sk->accent, 1), glow = C3(sk->glow, 1);
    if (sk->trail == TR_RAINBOW) glow = ColorFromHSV(fmodf(t * 90.0f + (float)b->id * 40.0f, 360.0f), 0.8f, 1.0f);
    Color suit = col(24, 26, 38, 1), tire = col(16, 16, 22, 1), metal = col(170, 176, 195, 1);
    float lz = b->lean * 0.28f, phase = b->wheel_phase * 34.0f;
    Vector3 H = P3(0.12f, 1.78f, lz * 1.4f);

    rlPushMatrix(); rlTranslatef(b->pos.x * S3, 0, b->pos.y * S3); rlRotatef(-b->angle * RAD2DEG, 0, 1, 0);        /* +X = l-9eddam */
    DrawCylinderEx(P3(0, 0.02f, 0), P3(0, 0.03f, 0), 1.5f, 1.5f, 16, col(0, 0, 0, 0.35f));                         /* dell */
    if (glow_fx) {                                                                                                   /* underglow + projecteur */
        BeginBlendMode(BLEND_ADDITIVE); rlDisableDepthMask();
        DrawCylinderEx(P3(0, 0.05f, 0), P3(0, 0.06f, 0), 2.5f + (b->boosting ? 0.8f : 0), 2.5f, 20, col(glow.r, glow.g, glow.b, 0.16f));
        tri3(P3(1.2f, 0.06f, 0), P3(9, 0.06f, -2.6f), P3(9, 0.06f, 2.6f), col(255, 255, 235, 0.07f));
        rlEnableDepthMask(); EndBlendMode();
    }
    if (R->has_bike_model) {                                                                                         /* l-model dyalk */
        float s = R->bike_model_scale; Color tint = col(sk->body[0], sk->body[1], sk->body[2], 1);
        rlRotatef(b->lean * 24.0f, 1, 0, 0);
        DrawModelEx(R->bike_model, P3(0, 0, 0), P3(0, 1, 0), BIKE_MODEL_YAW_OFFSET_DEG, P3(s, s, s), tint);
    } else {
        rlRotatef(b->lean * 24.0f, 1, 0, 0);                                                                         /* mayl f l-mnhani */
        wheel(R, P3(-0.95f, 0.38f, 0), 0.38f, 0.22f, phase, tire, accent);
        rlPushMatrix(); rlTranslatef(0.95f, 0.38f, 0); rlRotatef(-b->steer * RAD2DEG, 0, 1, 0);                      /* l-3jla l-9eddamiya kat-dour b l-steer */
        wheel(R, P3(0, 0, 0), 0.38f, 0.22f, phase, tire, accent);
        DrawCylinderEx(P3(0, 0, 0), P3(-0.28f, 0.78f, 0), 0.05f, 0.05f, 6, metal);
        DrawCylinderEx(P3(-0.28f, 0.8f, -0.55f), P3(-0.28f, 0.8f, 0.55f), 0.05f, 0.05f, 6, metal);
        rlPopMatrix();
        box(R, P3(0, 0.62f, 0), P3(2.0f, 0.30f, 0.48f), body);
        box(R, P3(0.95f, 0.64f, 0), P3(0.6f, 0.26f, 0.42f), accent);
        ball(R, P3(0.05f, 0.92f, 0), P3(0.55f, 0.27f, 0.31f), accent);
        box(R, P3(-0.5f, 0.82f, 0), P3(0.7f, 0.12f, 0.36f), suit);
        ball(R, P3(1.3f, 0.72f, 0), P3(0.13f, 0.13f, 0.15f), col(255, 255, 215, 1));
        box(R, P3(-1.05f, 0.72f, 0), P3(0.08f, 0.10f, 0.3f), col(255, 40, 40, 1));
        DrawCylinderEx(P3(-0.6f, 0.42f, 0.3f), P3(-1.25f, 0.5f, 0.3f), 0.06f, 0.09f, 6, metal);
        /* r-rider */
        ball(R, P3(-0.25f, 1.25f, lz), P3(0.30f, 0.52f, 0.30f), suit);
        box(R, P3(-0.27f, 1.32f, lz), P3(0.05f, 0.10f, 0.5f), body);
        DrawCylinderEx(P3(-0.1f, 1.35f, lz + 0.22f), P3(0.72f, 0.92f, 0.45f), 0.075f, 0.06f, 6, suit);
        DrawCylinderEx(P3(-0.1f, 1.35f, lz - 0.22f), P3(0.72f, 0.92f, -0.45f), 0.075f, 0.06f, 6, suit);
        DrawCylinderEx(P3(-0.35f, 0.95f, lz * 0.5f + 0.16f), P3(0.05f, 0.52f, 0.3f), 0.09f, 0.07f, 6, suit);
        DrawCylinderEx(P3(-0.35f, 0.95f, lz * 0.5f - 0.16f), P3(0.05f, 0.52f, -0.3f), 0.09f, 0.07f, 6, suit);
        if (sk->accessory != ACC_PUMPKIN) {
            ball(R, H, P3(0.23f, 0.23f, 0.23f), col(240, 242, 255, 1));
            ball(R, add3(H, P3(0.15f, -0.02f, 0)), P3(0.12f, 0.11f, 0.17f), col(20, 30, 60, 1));
            box(R, add3(H, P3(-0.05f, 0.0f, 0)), P3(0.5f, 0.05f, 0.12f), body);                                       /* chrit f l-khoud */
        }
        draw_accessory(R, sk, H, lz, t);
    }
    if (b->boosting) {                                                                                               /* lahb l-boost */
        BeginBlendMode(BLEND_ADDITIVE); rlDisableDepthMask();
        float fl = 0.75f + 0.25f * sinf(t * 70.0f + (float)b->id);
        DrawCylinderEx(P3(-1.2f, 0.5f, 0), P3(-1.2f - 2.6f * fl, 0.5f, 0), 0.26f, 0.0f, 8, col(255, 150, 40, 0.85f));
        DrawCylinderEx(P3(-1.2f, 0.5f, 0), P3(-1.2f - 1.6f * fl, 0.5f, 0), 0.14f, 0.0f, 8, col(255, 245, 200, 0.95f));
        rlEnableDepthMask(); EndBlendMode();
    }
    rlPopMatrix();
}

static void draw_bike_markers(Render* R, const Game* g) {
    for (int i = 0; i < g->n_bikes; i++) {
        const Bike* b = &g->bikes[i]; if (!b->alive || !b->human) continue;
        Vector3 p = W(b->pos, 3.9f + 0.15f * sinf(R->time * 4.0f));
        tri3(P3(p.x - 0.4f, p.y + 0.6f, p.z), P3(p.x + 0.4f, p.y + 0.6f, p.z), P3(p.x, p.y, p.z), col(255, 255, 255, 0.9f));     /* sahm fo9 l-la3ib */
    }
}

/* ---------------- match: l-3alam kamel + post-fx ---------------- */
void render_match(Render* R, const Game* g) {
    int sw = GetScreenWidth(), sh = GetScreenHeight(); Palette pal = palette(R->prof->theme);
    post_begin(&R->post, R->prof->theme, sw, sh);
    BeginMode3D(R->cam);
    draw_floor_grid(R, g->map.w, g->map.h, pal);
    draw_walls(R, g, pal); draw_pads(R, g); draw_coins(R, g);
    draw_trails(R, g, false);
    for (int i = 0; i < g->n_bikes; i++) if (g->bikes[i].alive) draw_bike3d(R, &g->bikes[i], R->time, pal.glow);
    draw_bike_markers(R, g);
    draw_particles(R, false);
    if (pal.glow) { BeginBlendMode(BLEND_ADDITIVE); rlDisableDepthMask(); draw_trails(R, g, true); rlEnableDepthMask(); EndBlendMode(); }
    BeginBlendMode(BLEND_ADDITIVE); rlDisableDepthMask();
    draw_particles(R, true);
    for (int i = 0; i < MAX_RINGS; i++) if (R->rings[i].t > 0) {
        const RingFx* r = &R->rings[i]; float k = r->t / 0.7f, rad = r->max_r * S3 * (1.0f - (1.0f - k) * (1.0f - k)); Vector3 c = W(r->p, 0.3f + k * 0.8f);
        for (int j = 0; j < 3; j++) DrawCircle3D(c, rad + (float)j * 0.08f, P3(1, 0, 0), 90, col(r->r, r->g, r->b, 0.85f * (1.0f - k)));
    }
    rlEnableDepthMask(); EndBlendMode();
    draw_zone(R, g);
    DrawCubeWires(P3(g->map.w * S3 * 0.5f, 2.0f, g->map.h * S3 * 0.5f), g->map.w * S3, 4.0f, g->map.h * S3, pal.wall_wire);
    EndMode3D();
    post_end(&R->post, R->prof->theme, sw, sh);
    if (R->flash > 0) DrawRectangle(0, 0, sw, sh, col(255, 255, 255, R->flash * 0.5f));
}

/* ---------------- 8. showroom (l-menu w l-shop) ---------------- */
void render_showroom(Render* R, int skin_idx, float t, float shift) {
    int sw = GetScreenWidth(), sh = GetScreenHeight(); Palette pal = palette(R->prof->theme);
    static Bike show; memset(&show, 0, sizeof show);
    show.alive = true; show.skin = skin_idx; show.angle = t * 0.6f; show.speed = 120.0f; show.id = 0;
    show.wheel_phase = t * 40.0f; show.lean = 0.25f * sinf(t * 1.2f); show.steer = 0.2f * sinf(t * 1.2f);
    const Skin* sk = skin_get(skin_idx); show.cr = sk->glow[0]; show.cg = sk->glow[1]; show.cb = sk->glow[2];
    R->time = t;

    /* particles dyal l-style (tlj, jmr, njoum) */
    R->fx_acc[0] += GetFrameTime() * 30.0f;
    while (R->fx_acc[0] >= 1.0f && sk->fx != FX_NONE) { R->fx_acc[0] -= 1.0f;
        float a = rng_range(&R->rng, 0, 2 * PI), rr = rng_range(&R->rng, 20, 160); Vec2 p = v2(cosf(a) * rr, sinf(a) * rr);
        if (sk->fx == FX_SNOW) emit(R, P_SNOW, p, 4.0f, v2(rng_range(&R->rng, -8, 8), rng_range(&R->rng, -8, 8)), -rng_range(&R->rng, 1.2f, 2.2f), 2.4f, 0.1f, 255, 255, 255, 0, 0, 0);
        else if (sk->fx == FX_EMBERS) emit(R, P_EMBER, p, 0.2f, v2(0, 0), rng_range(&R->rng, 1.2f, 3.0f), 1.3f, 0.09f, sk->glow[0], sk->glow[1], sk->glow[2], 0, 0, 0);
        else emit(R, P_EMBER, p, rng_range(&R->rng, 0.3f, 3.0f), v2(0, 0), 0.3f, 1.0f, 0.1f, 255, 245, 190, 0, 0, 0);
    }
    update_particles(R, GetFrameTime());
    R->cam_target = v2(0, 0); R->view = (Rect){ -4000, -4000, 8000, 8000 };

    post_begin(&R->post, R->prof->theme, sw, sh);
    R->cam.position = P3(-shift * 3.2f, 3.4f, 8.4f); R->cam.target = P3(-shift * 3.2f, 1.1f, 0); R->cam.up = P3(0, 1, 0); R->cam.fovy = 42; R->cam.projection = CAMERA_PERSPECTIVE;
    BeginMode3D(R->cam);
    DrawCylinderEx(P3(0, -0.4f, 0), P3(0, 0.0f, 0), 4.6f, 4.4f, 40, pal.wall);
    DrawCircle3D(P3(0, 0.01f, 0), 4.45f, P3(1, 0, 0), 90, pal.wall_wire);
    DrawCircle3D(P3(0, 0.01f, 0), 3.2f, P3(1, 0, 0), 90, col(pal.wall_wire.r, pal.wall_wire.g, pal.wall_wire.b, 0.4f));
    DrawPlane(P3(0, -0.45f, 0), (Vector2){ 200, 200 }, pal.floor);
    for (int i = -20; i <= 20; i++) { DrawLine3D(P3((float)i * 2.5f, -0.44f, -50), P3((float)i * 2.5f, -0.44f, 50), pal.grid_major); DrawLine3D(P3(-50, -0.44f, (float)i * 2.5f), P3(50, -0.44f, (float)i * 2.5f), pal.grid_major); }
    rlPushMatrix(); rlTranslatef(0, 0.1f, 0); rlScalef(1.35f, 1.35f, 1.35f);
    show.pos = v2(0, 0); draw_bike3d(R, &show, t, pal.glow);
    rlPopMatrix();
    draw_particles(R, false);
    BeginBlendMode(BLEND_ADDITIVE); rlDisableDepthMask(); draw_particles(R, true); rlEnableDepthMask(); EndBlendMode();
    EndMode3D();
    post_end(&R->post, R->prof->theme, sw, sh);
}

#include "bike.h"
#include <string.h>

void bike_reset(Bike* b, int id, Vec2 pos, float angle, bool human, int level, unsigned char r, unsigned char g, unsigned char bl) {
    memset(b, 0, sizeof *b);
    b->id = id; b->alive = true; b->human = human; b->level = level;
    b->cr = r; b->cg = g; b->cb = bl;
    b->pos = pos; b->angle = angle; b->target_angle = angle; b->speed = 0.0f;
    b->energy = ENERGY_MAX; b->killer = -1;
    b->trail[0].p = pos; b->trail[0].t = 0; b->trail[0].w = 4; b->tr_n = 1;
}

void bike_update(Bike* b, float aim_angle, bool want_boost, float turn_rate, float dt) {
    /* boost + energy */
    if (b->boosting) {
        if (!want_boost || b->energy <= 0.0f) { b->boosting = false; b->regen_wait = BOOST_REGEN_WAIT; }
    } else if (want_boost && b->energy >= BOOST_MIN_START) b->boosting = true;
    if (b->boosting) { b->energy -= BOOST_DRAIN * dt; if (b->energy < 0) b->energy = 0; }
    else if (b->regen_wait > 0) b->regen_wait -= dt;
    else { b->energy += BOOST_REGEN * dt; if (b->energy > ENERGY_MAX) b->energy = ENERGY_MAX; }
    if (b->pad_boost > 0) b->pad_boost -= dt;

    /* speed */
    float mult = (b->boosting ? BOOST_MULT : 1.0f) * (b->pad_boost > 0 ? PAD_MULT : 1.0f);
    b->speed = approachf(b->speed, BIKE_SPEED * mult, SPEED_ACCEL * dt);

    /* steering (turn rate capped) */
    float rate = turn_rate * (b->boosting ? 0.85f : 1.0f);
    float old = b->angle;
    b->angle = turn_toward(b->angle, aim_angle, rate * dt);
    float tr = dt > 0 ? wrap_pi(b->angle - old) / dt : 0;
    b->turn_rate_cur = lerpf(b->turn_rate_cur, tr, clampf(dt * 14.0f, 0, 1));

    /* animation: lean, wheel steering, wheel spin */
    float want = clampf(b->turn_rate_cur / PLAYER_TURN, -1.0f, 1.0f);
    b->lean  = lerpf(b->lean,  want,        clampf(dt * 9.0f, 0, 1));
    b->steer = lerpf(b->steer, want * 0.60f, clampf(dt * 14.0f, 0, 1));
    b->wheel_phase += b->speed * dt * 0.22f;

    /* movement */
    b->pos.x += cosf(b->angle) * b->speed * dt;
    b->pos.y += sinf(b->angle) * b->speed * dt;
    b->alive_time += dt;
}

const TrailPt* bike_trail_at(const Bike* b, int i) { return &b->trail[(b->tr_head + i) % MAX_TRAIL]; }

void bike_trail_add(Bike* b, float now) {
    if (b->tr_n > 0) {
        const TrailPt* last = bike_trail_at(b, b->tr_n - 1);
        float dx = b->pos.x - last->p.x, dy = b->pos.y - last->p.y;
        if (dx * dx + dy * dy < TRAIL_STEP * TRAIL_STEP) return;
    }
    if (b->tr_n == MAX_TRAIL) { b->tr_head = (b->tr_head + 1) % MAX_TRAIL; b->tr_n--; }
    TrailPt* p = &b->trail[(b->tr_head + b->tr_n) % MAX_TRAIL];
    p->p = b->pos; p->t = now; p->w = b->boosting ? 7.0f : 4.0f;
    b->tr_n++;
}

void bike_trail_expire(Bike* b, float now) {
    if (TRAIL_LIFETIME <= 0) return;
    while (b->tr_n > 1 && now - b->trail[b->tr_head].t > TRAIL_LIFETIME) { b->tr_head = (b->tr_head + 1) % MAX_TRAIL; b->tr_n--; }
}

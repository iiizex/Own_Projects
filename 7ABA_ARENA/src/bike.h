#ifndef BIKE_H
#define BIKE_H
/* Bike: its state + physics (steering, speed, boost) + trail + animation data (lean, steer, wheel). */
#include "config.h"
#include "util.h"

#define CAUSE_NONE   0
#define CAUSE_WALL   1
#define CAUSE_TRAIL  2    /* another bike's trail */
#define CAUSE_SELF   3    /* own trail */
#define CAUSE_ZONE   4

typedef struct { Vec2 p; float t; float w; } TrailPt;

typedef struct {
    int   id; bool alive, human; int level; int skin; char name[20];
    unsigned char cr, cg, cb;
    Vec2  pos; float angle, speed;
    /* animation (used by the renderer) */
    float turn_rate_cur, lean, steer, wheel_phase;
    /* boost */
    float energy; bool boosting; float regen_wait, pad_boost;
    /* round stats */
    int   kills, killer, cause; float alive_time, death_time; bool derezzed;
    /* bot */
    float think_t, target_angle; bool want_boost; float aggr; int side_pref;
    /* trail: ring buffer, oldest at tr_head */
    TrailPt trail[MAX_TRAIL]; int tr_head, tr_n;
} Bike;

void bike_reset(Bike* b, int id, Vec2 pos, float angle, bool human, int level, unsigned char r, unsigned char g, unsigned char bl);
void bike_update(Bike* b, float aim_angle, bool want_boost, float turn_rate, float dt);
void bike_trail_add(Bike* b, float now);
void bike_trail_expire(Bike* b, float now);
const TrailPt* bike_trail_at(const Bike* b, int i);     /* i = 0 -> oldest */
#endif

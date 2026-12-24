#ifndef GRID_H
#define GRID_H
/* The grid is the world's "memory": each cell (FINE x FINE pixels) knows whether it holds a wall or a bike's trail.
 * This lets collision and bots check instantly whether something is there, without doing line-intersection math.
 * A second, coarser grid (AI_CELL) is used by the bots to see the "free area". */
#include "config.h"
#include "util.h"
#include "map.h"

#define OWNER_EMPTY 0
#define OWNER_WALL  250
/* result of grid_blocked: 0 = free, 1..8 = trail of bike (n-1), plus these values: */
#define HIT_NONE    0
#define HIT_WALL    100
#define HIT_BORDER  101
#define HIT_ZONE    102

typedef struct {
    int   fw, fh, aw, ah;                 /* dimensions in cells */
    float world_w, world_h;
    float now;                            /* round time (seconds) */
    Rect  zone;                           /* the safe area */
    unsigned char owner[FINE_MAX_H][FINE_MAX_W];
    float         stamp[FINE_MAX_H][FINE_MAX_W];   /* time the cell was written */
    unsigned char ai_wall[AI_MAX_H][AI_MAX_W];
    float         ai_until[AI_MAX_H][AI_MAX_W];    /* coarse cell blocked until this time */
} Grid;

void grid_reset(Grid* g, const Map* m);
void grid_stamp(Grid* g, Vec2 a, Vec2 b, int id);          /* lay a trail from a to b */
void grid_unstamp(Grid* g, Vec2 p, int id);                /* erase bike id's trail around p */
int  grid_blocked(const Grid* g, Vec2 p, int me, int r);   /* r = how many cells around the point (1 = 3x3) */
bool grid_ai_blocked(const Grid* g, int cx, int cy);
#endif

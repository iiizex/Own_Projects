#ifndef MAP_H
#define MAP_H
/* Data-driven map: written in ASCII (in a file or in code).
 *
 *   #  wall (full tile)        o  pillar (small post in the middle of a tile)
 *   +  boost pad               S  spawn (where a bike starts, facing the center)
 *   .  or space = empty floor
 * The outer wall is added automatically around the map edges. */
#include "config.h"
#include "util.h"

typedef struct { Rect r; unsigned char kind; } WallRect;   /* kind 0 = wall, 1 = pillar */
typedef struct { Vec2 pos; float angle; } Spawn;

typedef struct {
    char     name[32];
    int      cols, rows;
    float    w, h;                                  /* world size in pixels */
    char     tile[MAP_MAX_ROWS][MAP_MAX_COLS];
    WallRect walls[MAX_WALL_RECTS]; int n_walls;    /* walls merged into rects (fewer than tile-by-tile) */
    Spawn    spawns[MAX_SPAWNS];    int n_spawns;   /* sorted by angle around the center */
    Vec2     pads[MAX_PADS];        int n_pads;
} Map;

bool map_load_lines(Map* m, const char* const* lines, int n_lines, const char* name, char* err, int err_cap);
bool map_load_file(Map* m, const char* path, char* err, int err_cap);
void map_default(Map* m);
/* pick n well-spread spawns around the center (spawn 0 and spawn n/2 end up opposite each other) */
int  map_pick_spawns(const Map* m, int n, Rng* rng, int* out_idx);
#endif

#ifndef MAP_H
#define MAP_H
/* Map data-driven: kat-tktb b ASCII (f fichier wla f l-code).
 *
 *   #  7ayt (tile kamla)      o  pillar (3amoud s8ir f nss tile)
 *   +  boost pad               S  spawn (nqta fin kat-bda l-moto, kat-chouf l-markaz)
 *   .  wla fra8 = arD khawya
 * L-7ayt l-kharijiya katzad wa7dha 3la 7waf l-map. */
#include "config.h"
#include "util.h"

typedef struct { Rect r; unsigned char kind; } WallRect;   /* kind 0 = 7ayt, 1 = pillar */
typedef struct { Vec2 pos; float angle; } Spawn;

typedef struct {
    char     name[32];
    int      cols, rows;
    float    w, h;                                  /* 7ajm l-3alam b l-pixel */
    char     tile[MAP_MAX_ROWS][MAP_MAX_COLS];
    WallRect walls[MAX_WALL_RECTS]; int n_walls;    /* l-7yout mjmou3in (rqm a9al mn tile-by-tile) */
    Spawn    spawns[MAX_SPAWNS];    int n_spawns;   /* mrtbin b z-zawiya 7wala l-markaz */
    Vec2     pads[MAX_PADS];        int n_pads;
} Map;

bool map_load_lines(Map* m, const char* const* lines, int n_lines, const char* name, char* err, int err_cap);
bool map_load_file(Map* m, const char* path, char* err, int err_cap);
void map_default(Map* m);
/* khtar n spawns mfrqin mzyan 7wala l-markaz (spawn 0 w spawn n/2 kay-ykounou mqabel b3d) */
int  map_pick_spawns(const Map* m, int n, Rng* rng, int* out_idx);
#endif

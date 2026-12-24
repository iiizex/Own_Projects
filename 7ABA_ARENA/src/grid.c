#include "grid.h"
#include <string.h>

static void fill_rect(Grid* g, Rect r) {
    int x0 = (int)(r.x / FINE), x1 = (int)((r.x + r.w - 0.01f) / FINE);
    int y0 = (int)(r.y / FINE), y1 = (int)((r.y + r.h - 0.01f) / FINE);
    for (int y = y0; y <= y1 && y < g->fh; y++) for (int x = x0; x <= x1 && x < g->fw; x++) if (x >= 0 && y >= 0) g->owner[y][x] = OWNER_WALL;
    int ax0 = (int)(r.x / AI_CELL), ax1 = (int)((r.x + r.w - 0.01f) / AI_CELL);
    int ay0 = (int)(r.y / AI_CELL), ay1 = (int)((r.y + r.h - 0.01f) / AI_CELL);
    for (int y = ay0; y <= ay1 && y < g->ah; y++) for (int x = ax0; x <= ax1 && x < g->aw; x++) if (x >= 0 && y >= 0) g->ai_wall[y][x] = 1;
}

void grid_reset(Grid* g, const Map* m) {
    memset(g->owner, 0, sizeof g->owner);
    memset(g->ai_wall, 0, sizeof g->ai_wall);
    memset(g->ai_until, 0, sizeof g->ai_until);
    g->world_w = m->w; g->world_h = m->h;
    g->fw = (int)ceilf(m->w / FINE); g->fh = (int)ceilf(m->h / FINE);
    g->aw = (int)ceilf(m->w / AI_CELL); g->ah = (int)ceilf(m->h / AI_CELL);
    g->now = 0; g->zone = (Rect){ 0, 0, m->w, m->h };
    for (int i = 0; i < m->n_walls; i++) fill_rect(g, m->walls[i].r);
}

void grid_stamp(Grid* g, Vec2 a, Vec2 b, int id) {
    float dx = b.x - a.x, dy = b.y - a.y, d = sqrtf(dx * dx + dy * dy);
    int steps = (int)(d / 2.5f) + 1;
    float until = TRAIL_LIFETIME > 0 ? g->now + TRAIL_LIFETIME : 1e30f;
    for (int i = 0; i <= steps; i++) {
        float t = (float)i / (float)steps;
        float px = a.x + dx * t, py = a.y + dy * t;
        int cx = (int)(px / FINE), cy = (int)(py / FINE);
        if (cx >= 0 && cy >= 0 && cx < g->fw && cy < g->fh && g->owner[cy][cx] != OWNER_WALL) {
            g->owner[cy][cx] = (unsigned char)(id + 1); g->stamp[cy][cx] = g->now;
        }
        int ax = (int)(px / AI_CELL), ay = (int)(py / AI_CELL);
        if (ax >= 0 && ay >= 0 && ax < g->aw && ay < g->ah && g->ai_until[ay][ax] < until) g->ai_until[ay][ax] = until;
    }
}

void grid_unstamp(Grid* g, Vec2 p, int id) {
    int cx = (int)(p.x / FINE), cy = (int)(p.y / FINE);
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        int x = cx + i, y = cy + j;
        if (x >= 0 && y >= 0 && x < g->fw && y < g->fh && g->owner[y][x] == (unsigned char)(id + 1)) g->owner[y][x] = OWNER_EMPTY;
    }
    int ax = (int)(p.x / AI_CELL), ay = (int)(p.y / AI_CELL);
    if (ax >= 0 && ay >= 0 && ax < g->aw && ay < g->ah) g->ai_until[ay][ax] = 0;
}

int grid_blocked(const Grid* g, Vec2 p, int me, int r) {
    if (p.x < 0 || p.y < 0 || p.x >= g->world_w || p.y >= g->world_h) return HIT_BORDER;
    if (!rect_contains(g->zone, p)) return HIT_ZONE;
    int cx = (int)(p.x / FINE), cy = (int)(p.y / FINE);
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
        int x = cx + i, y = cy + j;
        if (x < 0 || y < 0 || x >= g->fw || y >= g->fh) continue;
        unsigned char o = g->owner[y][x];
        if (o == OWNER_EMPTY) continue;
        if (o == OWNER_WALL) return HIT_WALL;
        float age = g->now - g->stamp[y][x];
        if (TRAIL_LIFETIME > 0 && age > TRAIL_LIFETIME) continue;          /* old trail, expired */
        if ((o - 1) == me && age < SELF_GRACE) continue;                  /* own fresh trail */
        return o;
    }
    return HIT_NONE;
}

bool grid_ai_blocked(const Grid* g, int cx, int cy) {
    if (cx < 0 || cy < 0 || cx >= g->aw || cy >= g->ah) return true;
    if (g->ai_wall[cy][cx]) return true;
    if (g->ai_until[cy][cx] > g->now) return true;
    Vec2 c = v2((cx + 0.5f) * AI_CELL, (cy + 0.5f) * AI_CELL);
    return !rect_contains(g->zone, c);
}

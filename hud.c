/* hud.c - l-2D overlay dyal l-match: stats, coins, round x/5, boost, minimap, kill feed, overlays (round/match over, pause). */
#include "render.h"
#include <stdio.h>
#include <string.h>

static const char* LEVEL_NAME[3] = { "EASY", "MEDIUM", "HARD" };
static Color col(unsigned char r, unsigned char g, unsigned char b, float a) { return (Color){ r, g, b, (unsigned char)(clampf(a, 0, 1) * 255.0f) }; }
static void text_c(const char* t, int cx, int y, int size, Color c) { int w = MeasureText(t, size); DrawText(t, cx - w / 2 + 2, y + 2, size, (Color){ 0, 0, 0, 170 }); DrawText(t, cx - w / 2, y, size, c); }
static void text_l(const char* t, int x, int y, int size, Color c) { DrawText(t, x + 1, y + 1, size, (Color){ 0, 0, 0, 170 }); DrawText(t, x, y, size, c); }
static void bike_name(const Game* g, int id, char* out, size_t cap, const Profile* p) { if (id == 0) snprintf(out, cap, "%s", p->name); else snprintf(out, cap, "%s", g->bikes[id].name[0] ? g->bikes[id].name : "Bot"); }

static void draw_minimap(const Render* R, const Game* g, int x, int y, int w) {
    const Map* m = &g->map; float s = (float)w / m->w; int h = (int)(m->h * s);
    DrawRectangle(x - 4, y - 4, w + 8, h + 8, (Color){ 0, 0, 0, 150 });
    DrawRectangle(x, y, w, h, (Color){ 8, 10, 24, 220 });
    for (int i = 0; i < m->n_walls; i++) { const Rect* r = &m->walls[i].r; DrawRectangle(x + (int)(r->x * s), y + (int)(r->y * s), (int)(r->w * s) + 1, (int)(r->h * s) + 1, m->walls[i].kind ? (Color){ 150, 50, 160, 255 } : (Color){ 40, 90, 170, 255 }); }
    for (int i = 0; i < m->n_pads; i++) DrawCircle(x + (int)(m->pads[i].x * s), y + (int)(m->pads[i].y * s), 2.0f, g->pad_cd[i] > 0 ? (Color){ 90, 70, 30, 255 } : (Color){ 255, 170, 0, 255 });
    for (int i = 0; i < MAX_COINS; i++) if (g->coins[i].active) DrawCircle(x + (int)(g->coins[i].pos.x * s), y + (int)(g->coins[i].pos.y * s), 3.0f, (Color){ 255, 215, 0, 255 });
    for (int i = 0; i < g->n_bikes; i++) {
        const Bike* b = &g->bikes[i];
        for (int k = 0; k < b->tr_n; k += 8) { const TrailPt* p = bike_trail_at(b, k); float f = TRAIL_LIFETIME > 0 ? clampf((TRAIL_LIFETIME - (g->now - p->t)) / 3.0f, 0.0f, 1.0f) : 1.0f; if (b->alive || !b->derezzed) DrawRectangle(x + (int)(p->p.x * s), y + (int)(p->p.y * s), 2, 2, col(b->cr, b->cg, b->cb, 0.8f * f)); }
    }
    if (g->zone_active) DrawRectangleLines(x + (int)(g->zone.x * s), y + (int)(g->zone.y * s), (int)(g->zone.w * s), (int)(g->zone.h * s), (Color){ 255, 70, 70, 255 });
    DrawRectangleLines(x, y, w, h, (Color){ 0, 200, 255, 255 });
    for (int i = 0; i < g->n_bikes; i++) if (g->bikes[i].alive) {
        const Bike* b = &g->bikes[i]; int px = x + (int)(b->pos.x * s), py = y + (int)(b->pos.y * s);
        DrawCircle(px, py, b->human ? 4.5f : 3.5f, (Color){ b->cr, b->cg, b->cb, 255 });
        if (b->human) DrawCircleLines(px, py, 6.5f, WHITE);
    }
    (void)R;
}

void hud_draw(const Render* R, const Game* g) {
    int sw = GetScreenWidth(), sh = GetScreenHeight(), cx = sw / 2; char buf[200];
    const Bike* me = &g->bikes[0]; const Profile* P = R->prof; const Match* M = &g->match;

    snprintf(buf, sizeof buf, "%s   |   %s", P->name, LEVEL_NAME[g->level]); text_l(buf, 18, 14, 22, (Color){ 210, 235, 255, 255 });
    snprintf(buf, sizeof buf, "ROUND %d / %d      won %d   lost %d   draw %d", M->round, MATCH_ROUNDS, M->won, M->lost, M->drawn); text_l(buf, 18, 44, 18, (Color){ 160, 190, 230, 255 });
    DrawCircle(30, 86, 10, (Color){ 255, 205, 40, 255 }); DrawCircle(30, 86, 6, (Color){ 255, 236, 140, 255 });
    snprintf(buf, sizeof buf, "%d / %d", M->coins, MATCH_COIN_CAP); text_l(buf, 48, 74, 26, (Color){ 255, 220, 80, 255 });
    snprintf(buf, sizeof buf, "wallet %d  (+%d banked at match end)", P->coins, M->coins); text_l(buf, 18, 106, 14, (Color){ 170, 190, 220, 255 });
    if (M->coins >= MATCH_COIN_CAP) text_l("COIN CAP REACHED", 18, 126, 14, (Color){ 255, 170, 80, 255 });

    if (g->state == ST_PLAY || g->state == ST_OVER) {
        int t = (int)g->now; snprintf(buf, sizeof buf, "%d:%02d", t / 60, t % 60); text_c(buf, cx, 12, 34, WHITE);
        if (g->now < ZONE_START) { snprintf(buf, sizeof buf, "zone closes in %ds", (int)(ZONE_START - g->now) + 1); text_c(buf, cx, 50, 16, (Color){ 255, 170, 120, 255 }); }
        else if (g->now < ZONE_END) text_c("ZONE CLOSING!", cx, 50, 20, (Color){ 255, 90, 90, 255 });
        else text_c("FINAL ZONE", cx, 50, 20, (Color){ 255, 60, 60, 255 });
    }
    int py = 14;
    for (int i = 0; i < g->n_bikes; i++) {
        const Bike* b = &g->bikes[i]; char nm[32]; bike_name(g, i, nm, sizeof nm, P); Color c = (Color){ b->cr, b->cg, b->cb, b->alive ? 255 : 110 };
        DrawRectangle(sw - 270, py + 3, 12, 12, c);
        snprintf(buf, sizeof buf, "%s%s%s", nm, i == 0 ? "" : " ", i == 0 ? "" : LEVEL_NAME[b->level]); text_l(buf, sw - 250, py, 17, c);
        snprintf(buf, sizeof buf, "%d%s", b->kills, b->alive ? "" : "  X"); text_l(buf, sw - 60, py, 17, c); py += 22;
    }
    for (int i = 0; i < MAX_FEED; i++) if (R->feed[i].t > 0) text_l(R->feed[i].text, sw - 270, py + 12 + i * 20, 15, col(R->feed[i].r, R->feed[i].g, R->feed[i].b, clampf(R->feed[i].t, 0, 1)));

    int bw = 360, bx = cx - bw / 2, by = sh - 52;
    DrawRectangle(bx - 3, by - 3, bw + 6, 24, (Color){ 0, 0, 0, 160 });
    Color bc = me->boosting ? (Color){ 255, 170, 40, 255 } : (me->energy < BOOST_MIN_START ? (Color){ 120, 120, 140, 255 } : (Color){ 0, 220, 255, 255 });
    DrawRectangle(bx, by, (int)(bw * clampf(me->energy / ENERGY_MAX, 0, 1)), 18, bc); DrawRectangleLines(bx, by, bw, 18, (Color){ 220, 235, 255, 200 });
    text_c(me->pad_boost > 0 ? "PAD BOOST!" : "BOOST  [SPACE / CLICK]", cx, by + 1, 16, WHITE);

    if (P->cam_mode == CAM_CHASE && g->state == ST_PLAY && me->alive) {                      /* indicateur dyal steering */
        int sw2 = 200, sx = cx - sw2 / 2, sy = by - 18;
        DrawRectangle(sx, sy, sw2, 6, (Color){ 0, 0, 0, 140 }); DrawRectangle(cx - 1, sy - 2, 2, 10, (Color){ 220, 235, 255, 200 });
        int w = (int)(R->steer_in * (sw2 / 2)); DrawRectangle(w >= 0 ? cx : cx + w, sy, w >= 0 ? w : -w, 6, (Color){ 255, 220, 90, 230 });
    }
    int mmw = 270; draw_minimap(R, g, sw - mmw - 18, sh - (int)(mmw * g->map.h / g->map.w) - 22, mmw);

    if (g->state == ST_COUNTDOWN) {
        snprintf(buf, sizeof buf, "%d", (int)ceilf(g->timer)); text_c(buf, cx, sh / 2 - 150, 150, (Color){ 255, 230, 90, 255 });
        snprintf(buf, sizeof buf, "ROUND %d / %d", M->round, MATCH_ROUNDS); text_c(buf, cx, sh / 2 + 30, 34, WHITE);
        text_c(P->cam_mode == CAM_CHASE ? "mouse left/right (or A / D) = steer   SPACE/click = boost   C = camera   P = pause" : "mouse = steer   SPACE/click = boost   C = camera   wheel = zoom   P = pause", cx, sh / 2 + 80, 18, (Color){ 200, 220, 255, 255 });
        text_c("collect the gold coins (max 30 per match) - grab pads - stay inside the zone", cx, sh / 2 + 108, 18, (Color){ 255, 220, 120, 255 });
    } else if (g->state == ST_PLAY && g->now < 0.8f) text_c("GO!", cx, sh / 2 - 100, 120, (Color){ 120, 255, 150, 255 });

    if (g->state == ST_OVER) {
        DrawRectangle(0, 0, sw, sh, (Color){ 0, 0, 0, 130 });
        if (M->active && M->over) {
            bool won = M->won > M->lost;
            text_c("MATCH COMPLETE", cx, sh / 2 - 190, 72, won ? (Color){ 90, 255, 130, 255 } : (Color){ 255, 220, 100, 255 });
            snprintf(buf, sizeof buf, "rounds:  won %d   lost %d   draw %d      kills %d", M->won, M->lost, M->drawn, M->kills); text_c(buf, cx, sh / 2 - 90, 26, WHITE);
            snprintf(buf, sizeof buf, "+ %d coins", M->coins); text_c(buf, cx, sh / 2 - 40, 60, (Color){ 255, 215, 60, 255 });
            snprintf(buf, sizeof buf, "wallet after banking: %d", P->coins + M->coins); text_c(buf, cx, sh / 2 + 36, 22, (Color){ 220, 230, 255, 255 });
            text_c("click or SPACE: back to the menu", cx, sh / 2 + 90, 24, (Color){ 200, 220, 255, 255 });
        } else {
            const char* msg = g->result == RES_WIN ? "ROUND WON!" : (g->result == RES_LOSE ? "ROUND LOST" : "DRAW");
            Color c = g->result == RES_WIN ? (Color){ 90, 255, 130, 255 } : (g->result == RES_LOSE ? (Color){ 255, 85, 95, 255 } : WHITE);
            text_c(msg, cx, sh / 2 - 130, 96, c);
            snprintf(buf, sizeof buf, "survived %.1fs     kills %d     coins this match %d / %d", me->alive_time, me->kills, M->coins, MATCH_COIN_CAP); text_c(buf, cx, sh / 2 - 10, 24, WHITE);
            snprintf(buf, sizeof buf, "click or SPACE: round %d / %d", M->round + 1, MATCH_ROUNDS); text_c(buf, cx, sh / 2 + 40, 24, (Color){ 200, 220, 255, 255 });
        }
    }
    if (R->paused) {
        DrawRectangle(0, 0, sw, sh, (Color){ 0, 0, 0, 150 });
        text_c("PAUSED", cx, sh / 2 - 110, 80, WHITE);
        snprintf(buf, sizeof buf, "match in progress: round %d / %d  -  you can't leave before it ends", M->round, MATCH_ROUNDS); text_c(buf, cx, sh / 2 - 10, 22, (Color){ 255, 200, 120, 255 });
        text_c("(closing the window forfeits this match's coins)", cx, sh / 2 + 22, 18, (Color){ 200, 150, 120, 255 });
        text_c("press P or ESC to resume", cx, sh / 2 + 66, 24, (Color){ 200, 220, 255, 255 });
    }
}

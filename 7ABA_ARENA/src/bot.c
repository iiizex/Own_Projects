/* ======================================================================
 *  bot.c  -  how the bots think (no random movement).
 *
 *  Each "think" (a few times per second), the bot does this:
 *   1. generates a number of candidate directions (a fan around its heading).
 *   2. each direction is SIMULATED: "if I turn this way at my own turn-rate limit and keep
 *      going, how long do I survive before hitting a wall/trail?" (sim_path)
 *   3. directions that get it killed are ranked last (very low score).
 *   4. safe directions are scored by:
 *        - flood  : how much free space is reachable from that point (avoids dead ends)
 *        - voronoi: how much area it can reach before the opponent (hard only): tries to shrink the opponent's area
 *        - intercept: predicts where the opponent will be and tries to cut them off
 *        - zone   : if the zone is shrinking, head back to the center
 *   5. picks the direction with the highest score and decides whether to boost.
 *  Easy: short sight, slow thinking => makes mistakes in tight spots.
 *  Hard: long sight, fast thinking, and computes area control and intercepts.
 * ====================================================================== */
#include "bot.h"
#include <string.h>
#include <stdio.h>

typedef struct {
    float think_every, turn_rate, horizon, fan;
    int   ncand;
    bool  flood, voronoi, boost;
    float aggression;
    float depth2;        /* weight of the second lookahead (0 = off) */
} BotCfg;

static BotCfg CFG[3] = {
    /* think  turn  horizon fan  cand flood  voro   boost  aggr  */
    { 0.22f, 3.0f, 0.60f, 1.4f, 7, false, false, false, 0.20f, 0.0f },   /* EASY   */
    { 0.12f, 3.6f, 1.00f, 1.5f, 7, true,  false, true,  0.30f, 0.0f },   /* MEDIUM */
    { 0.05f, 4.2f, 1.50f, 1.7f, 9, true,  true,  true,  1.00f, 1.0f },   /* HARD   */
};

float bot_think_interval(int level) { return CFG[level].think_every; }
float bot_turn_rate(int level)      { return CFG[level].turn_rate; }

/* ---------- 2. path simulation ---------- */
#define SIM_DT 0.03f
static float sim_path(const Grid* g, int me, Vec2 pos, float ang, float target, float speed, float rate, float horizon, Vec2* end, float* end_ang) {
    int steps = (int)(horizon / SIM_DT);
    for (int s = 0; s < steps; s++) {
        ang = turn_toward(ang, target, rate * SIM_DT);
        pos.x += cosf(ang) * speed * SIM_DT; pos.y += sinf(ang) * speed * SIM_DT;
        Vec2 head = v2_add(pos, v2_scale(v2_dir(ang), 3.0f));
        if (grid_blocked(g, head, me, 1)) { *end = pos; if (end_ang) *end_ang = ang; return (float)s * SIM_DT; }
    }
    *end = pos; if (end_ang) *end_ang = ang;
    return horizon;
}

/* ---------- 4. flood fill / voronoi on the coarse grid ---------- */
static int            q_idx[AI_MAX_W * AI_MAX_H];
static unsigned short vis_gen[AI_MAX_H][AI_MAX_W];
static unsigned char  claim[AI_MAX_H][AI_MAX_W];
static unsigned short gen_now;

static void new_gen(void) { if (++gen_now == 0) { memset(vis_gen, 0, sizeof vis_gen); gen_now = 1; } }

/* "inflation": cells near a wall/trail count as blocked, since the bike can't turn through a narrow gap
 * (turn radius ~64px). This keeps the bot out of dead ends that look roomy but are too tight. */
#ifndef AI_INFLATE
#define AI_INFLATE 1
#endif
static unsigned short blk_gen[AI_MAX_H][AI_MAX_W];
static unsigned char  blk_val[AI_MAX_H][AI_MAX_W];
static unsigned short blk_now;
static void blocked_cache_reset(void) { if (++blk_now == 0) { memset(blk_gen, 0, sizeof blk_gen); blk_now = 1; } }
static bool ai_blocked(const Grid* g, int cx, int cy) {
    if (cx < 0 || cy < 0 || cx >= g->aw || cy >= g->ah) return true;
    if (blk_gen[cy][cx] == blk_now) return blk_val[cy][cx] != 0;
    bool b = grid_ai_blocked(g, cx, cy);
#if AI_INFLATE
    if (!b) b = grid_ai_blocked(g, cx + 1, cy) || grid_ai_blocked(g, cx - 1, cy) || grid_ai_blocked(g, cx, cy + 1) || grid_ai_blocked(g, cx, cy - 1);
#endif
    blk_gen[cy][cx] = blk_now; blk_val[cy][cx] = b;
    return b;
}
static int cell_of(const Grid* g, Vec2 p) {
    int cx = (int)(p.x / AI_CELL), cy = (int)(p.y / AI_CELL);
    cx = cx < 0 ? 0 : (cx >= g->aw ? g->aw - 1 : cx); cy = cy < 0 ? 0 : (cy >= g->ah ? g->ah - 1 : cy);
    return cy * AI_MAX_W + cx;
}
static const int DX4[4] = { 1, -1, 0, 0 }, DY4[4] = { 0, 0, 1, -1 };

static int flood_count(const Grid* g, Vec2 start, int limit) {
    new_gen();
    int qh = 0, qt = 0, count = 1, s = cell_of(g, start);
    q_idx[qt++] = s; vis_gen[s / AI_MAX_W][s % AI_MAX_W] = gen_now;
    while (qh < qt && count < limit) {
        int cur = q_idx[qh++], cx = cur % AI_MAX_W, cy = cur / AI_MAX_W;
        for (int k = 0; k < 4; k++) {
            int nx = cx + DX4[k], ny = cy + DY4[k];
            if (nx < 0 || ny < 0 || nx >= g->aw || ny >= g->ah || vis_gen[ny][nx] == gen_now || ai_blocked(g, nx, ny)) continue;
            vis_gen[ny][nx] = gen_now; q_idx[qt++] = ny * AI_MAX_W + nx; count++;
        }
    }
    return count;
}

/* territory: cells it reaches first (ties go to the opponent = conservative estimate) */
static void voronoi(const Grid* g, Vec2 me, const Vec2* opp, int n_opp, int* mine, int* theirs) {
    new_gen();
    int qh = 0, qt = 0; *mine = 0; *theirs = 0;
    for (int i = 0; i < n_opp; i++) {
        int s = cell_of(g, opp[i]);
        if (vis_gen[s / AI_MAX_W][s % AI_MAX_W] == gen_now) continue;
        vis_gen[s / AI_MAX_W][s % AI_MAX_W] = gen_now; claim[s / AI_MAX_W][s % AI_MAX_W] = 2; q_idx[qt++] = s;
    }
    int ms = cell_of(g, me);
    if (vis_gen[ms / AI_MAX_W][ms % AI_MAX_W] != gen_now) { vis_gen[ms / AI_MAX_W][ms % AI_MAX_W] = gen_now; claim[ms / AI_MAX_W][ms % AI_MAX_W] = 1; q_idx[qt++] = ms; }
    while (qh < qt) {
        int cur = q_idx[qh++], cx = cur % AI_MAX_W, cy = cur / AI_MAX_W; unsigned char who = claim[cy][cx];
        if (who == 1) (*mine)++; else (*theirs)++;
        for (int k = 0; k < 4; k++) {
            int nx = cx + DX4[k], ny = cy + DY4[k];
            if (nx < 0 || ny < 0 || nx >= g->aw || ny >= g->ah || vis_gen[ny][nx] == gen_now || ai_blocked(g, nx, ny)) continue;
            vis_gen[ny][nx] = gen_now; claim[ny][nx] = who; q_idx[qt++] = ny * AI_MAX_W + nx;
        }
    }
}

/* ---------- main think ---------- */
void bot_think(Game* g, int me) {
    Bike* b = &g->bikes[me];
    const BotCfg* C = &CFG[b->level];
    const Grid* gr = &g->grid;
    float speed = b->speed > 60.0f ? b->speed : BIKE_SPEED;
    blocked_cache_reset();

    /* opponents: nearest 2 (with their predicted position at the end of the horizon) */
    int cnt = 0; int cidx[MAX_BIKES]; float cdist[MAX_BIKES];
    for (int j = 0; j < g->n_bikes; j++) {
        if (j == me || !g->bikes[j].alive) continue;
        cidx[cnt] = j; cdist[cnt] = v2_dist(g->bikes[j].pos, b->pos); cnt++;
    }
    int n_opp = cnt < 2 ? cnt : 2;
    Vec2 opp[2], opp_now[2]; float opp_dist[2];
    for (int k = 0; k < n_opp; k++) {                                   /* selection sort: nearest at index 0 */
        int m = k;
        for (int j = k + 1; j < cnt; j++) if (cdist[j] < cdist[m]) m = j;
        int ti = cidx[k]; cidx[k] = cidx[m]; cidx[m] = ti;
        float td = cdist[k]; cdist[k] = cdist[m]; cdist[m] = td;
        const Bike* o = &g->bikes[cidx[k]];
        opp_dist[k] = cdist[k]; opp_now[k] = o->pos;
        Vec2 pr = v2_add(o->pos, v2_scale(v2_dir(o->angle), o->speed * C->horizon));
        opp[k] = v2(clampf(pr.x, 5, g->map.w - 5), clampf(pr.y, 5, g->map.h - 5));
    }

    float best_score = -1e30f, best_ang = b->angle, best_frac = 0, best_off = 0;
    for (int k = 0; k < C->ncand; k++) {
        float off = (C->ncand == 1) ? 0.0f : (-1.0f + 2.0f * (float)k / (float)(C->ncand - 1)) * C->fan;
        float cand = wrap_pi(b->angle + off);
        Vec2 end; float end_ang; float surv = sim_path(gr, me, b->pos, b->angle, cand, speed, C->turn_rate, C->horizon, &end, &end_ang);
        float frac = surv / C->horizon, score;
        if (frac < 0.999f) score = frac * 60.0f - 300.0f * (1.0f - frac);              /* path leads to death: ranked last */
        else {
            score = 100.0f;
            if (C->depth2 > 0.0f) {                                                    /* second lookahead: from the end of the first path, 3 options */
                float best2 = 0.0f;
                for (int q = -1; q <= 1; q++) {
                    Vec2 e2; float s2 = sim_path(gr, me, end, end_ang, end_ang + (float)q * 0.9f, speed, C->turn_rate, C->horizon, &e2, NULL);
                    if (s2 > best2) best2 = s2;
                }
                float f2 = best2 / C->horizon;
                score += C->depth2 * (30.0f * f2 - 120.0f * (1.0f - f2) * (1.0f - f2));    /* path runs into a dead end after 1.5s: penalty */
            }
            if (C->flood)   score += 0.025f * (float)flood_count(gr, end, 1200);       /* +0..30: avoids dead ends */
            if (C->voronoi) {
                int mine, theirs;
                if (n_opp > 0) { voronoi(gr, end, opp, n_opp, &mine, &theirs); score += 55.0f * (float)(mine - theirs) / (float)(mine + theirs + 1); }   /* ratio: -55..+55 */
            }
            if (n_opp > 0) {
                Vec2 lead = opp[0];                                                    /* where the opponent will be */
                float to = atan2f(lead.y - b->pos.y, lead.x - b->pos.x);
                float near = opp_dist[0] < 1100.0f ? 1.0f : 0.25f;
                score += C->aggression * b->aggr * near * cosf(wrap_pi(cand - to)) * 14.0f;
                if (C->flood && v2_dist(end, opp[0]) < 70.0f) score -= 40.0f;          /* don't get close to the opponent's head */
            }
            if (C->flood && g->zone_active) {                                         /* zone is shrinking: return to the center */
                float ex = fminf(fminf(b->pos.x - g->zone.x, g->zone.x + g->zone.w - b->pos.x), fminf(b->pos.y - g->zone.y, g->zone.y + g->zone.h - b->pos.y));
                if (ex < 350.0f) {
                    float tc = atan2f(g->zone.y + g->zone.h * 0.5f - b->pos.y, g->zone.x + g->zone.w * 0.5f - b->pos.x);
                    score += (350.0f - ex) / 350.0f * 25.0f * cosf(wrap_pi(cand - tc));
                }
            }
        }
        if (fabsf(wrap_pi(cand - b->target_angle)) < 0.15f) score += 5.0f;             /* avoid dithering */
        score -= fabsf(off) * 3.0f + (float)b->side_pref * off * 0.4f;                 /* prefer going straight ahead */
#ifdef BOT_DEBUG
        if (me == 0) fprintf(stderr, "  cand off %+.2f frac %.2f score %7.1f\n", off, frac, score);
#endif
        if (score > best_score) { best_score = score; best_ang = cand; best_frac = frac; best_off = off; }
    }
#ifdef BOT_DEBUG
    if (me == 0) fprintf(stderr, "THINK t=%.2f pos=(%.0f,%.0f) head=%.2f -> chosen off %+.2f frac %.2f\n", g->now, b->pos.x, b->pos.y, b->angle, best_off, best_frac);
#endif
    b->target_angle = best_ang;

    /* boost */
    bool want = false;
    if (C->boost && best_frac >= 0.999f && fabsf(best_off) < 0.5f) {
        bool have = b->boosting ? b->energy > 8.0f : b->energy > (b->level == 2 ? 45.0f : 80.0f);
        if (have) {
            bool chase = n_opp > 0 && opp_dist[0] < 900.0f && fabsf(wrap_pi(atan2f(opp_now[0].y - b->pos.y, opp_now[0].x - b->pos.x) - b->angle)) < 0.7f;
            Vec2 far_end; float clear = sim_path(gr, me, b->pos, b->angle, b->angle, speed, C->turn_rate, 1.2f, &far_end, NULL);
            want = (b->level == 2 && chase) || clear >= 1.19f;
        }
    }
    b->want_boost = want;
}

#ifdef BOT_TUNING
/* testing tool: changes a difficulty level's parameters at runtime */
void bot_tune(int level, float think, float turn, float horizon, float fan, int ncand, int flood, int voronoi, int boost, float aggr) {
    CFG[level] = (BotCfg){ think, turn, horizon, fan, ncand, flood != 0, voronoi != 0, boost != 0, aggr, CFG[level].depth2 };
}
#endif

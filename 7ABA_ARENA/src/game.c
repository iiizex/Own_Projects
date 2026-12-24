#include "game.h"
#include "bot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void push_event(Game* g, int type, int who, int other, int cause, Vec2 pos) {
    if (g->ev_n >= 64) return;
    GameEvent* e = &g->ev[(g->ev_head + g->ev_n) % 64];
    e->type = type; e->who = who; e->other = other; e->cause = cause; e->pos = pos; g->ev_n++;
}
bool game_pop_event(Game* g, GameEvent* out) {
    if (g->ev_n == 0) return false;
    *out = g->ev[g->ev_head]; g->ev_head = (g->ev_head + 1) % 64; g->ev_n--; return true;
}

Game* game_create(const Map* m) {
    Game* g = (Game*)calloc(1, sizeof *g);
    if (!g) return NULL;
    g->map = *m; g->level = 1; g->bot_count = BOT_COUNT;
    rng_seed(&g->rng, 0xA4E4A5u);
    snprintf(g->scores_path, sizeof g->scores_path, "scores.txt");
    return g;
}
void game_destroy(Game* g) { free(g); }
void game_set_map(Game* g, const Map* m) { g->map = *m; }

Rect game_zone_at(const Game* g, float t) {
    float w = g->map.w, h = g->map.h;
    float k = clampf((t - ZONE_START) / (ZONE_END - ZONE_START), 0.0f, 1.0f);
    float hw = lerpf(w * 0.5f, ZONE_MIN_HALF_W, k), hh = lerpf(h * 0.5f, ZONE_MIN_HALF_H, k);
    return (Rect){ w * 0.5f - hw, h * 0.5f - hh, hw * 2, hh * 2 };
}


/* coins spread across the map (on empty tiles), away from spawns and pads and from each other. 40% inside the final zone. */
static void spawn_coins(Game* g) {
    for (int i = 0; i < MAX_COINS; i++) g->coins[i].active = false;
    if (!g->match.active || g->match.over) return;
    int remaining = MATCH_COIN_CAP - g->match.coins;
    if (remaining <= 0) return;
    int want = remaining < COINS_PER_ROUND ? remaining : COINS_PER_ROUND, placed = 0;
    Rect fz = game_zone_at(g, ZONE_END + 1.0f);
    for (int tries = 0; tries < 4000 && placed < want; tries++) {
        int r = (int)(rng_next(&g->rng) % (uint32_t)g->map.rows), c = (int)(rng_next(&g->rng) % (uint32_t)g->map.cols);
        if (g->map.tile[r][c] != '.') continue;
        Vec2 p = v2((c + 0.5f) * TILE, (r + 0.5f) * TILE);
        if (placed < (want * 4) / 10 && !rect_contains(fz, p)) continue;
        bool ok = true;
        for (int k = 0; k < g->map.n_spawns && ok; k++) if (v2_dist(p, g->map.spawns[k].pos) < 520.0f) ok = false;
        for (int k = 0; k < g->map.n_pads && ok; k++) if (v2_dist(p, g->map.pads[k]) < 110.0f) ok = false;
        for (int k = 0; k < placed && ok; k++) if (v2_dist(p, g->coins[k].pos) < 300.0f) ok = false;
        if (!ok) continue;
        g->coins[placed].pos = p; g->coins[placed].active = true; placed++;
    }
}

/* Moroccan bot names: each round uses different names (no duplicate name within a round) */
static const char* const BOT_NAMES[] = {
    "Yassine", "Mehdi", "Hamza", "Soufiane", "Anas", "Ayoub", "Reda", "Amine", "Youssef", "Zakaria",
    "Ilyas", "Oussama", "Badr", "Walid", "Karim", "Hicham", "Brahim", "Mustapha", "Said", "Khalid",
    "Salma", "Imane", "Meryem", "Hajar", "Khadija", "Sara", "Nour", "Aya", "Ghita", "Zineb",
    "Ikram", "Houda", "Chaimae", "Soukaina", "Fatima", "Yasmine", "Rim", "Kenza", "Othmane", "Taha",
    "Abdelilah", "Rachid", "Jamal", "Driss", "Nabil", "Saad", "Marouane", "Ismail", "Bilal", "Hassan",
};
#define N_BOT_NAMES ((int)(sizeof BOT_NAMES / sizeof BOT_NAMES[0]))

void game_new_round_custom(Game* g, int n, const int* spawn_idx, const bool* is_human) {
    grid_reset(&g->grid, &g->map);
    g->n_bikes = n; g->state = ST_COUNTDOWN; g->result = RES_NONE; g->timer = SPAWN_FREEZE;
    g->now = 0; g->ending = false; g->end_timer = 0; g->ev_n = 0; g->ev_head = 0;
    g->zone = (Rect){ 0, 0, g->map.w, g->map.h }; g->zone_active = false; g->grid.zone = g->zone;
    for (int i = 0; i < MAX_PADS; i++) g->pad_cd[i] = 0;
    int used[MAX_BIKES]; int name_used[MAX_BIKES];
    Rng name_rng = g->rng;                                       /* copy: does not affect physics/bots (stable tests) */
    for (int i = 0; i < n; i++) {
        const Spawn* s = &g->map.spawns[spawn_idx[i]];
        Bike* b = &g->bikes[i];
        int skin = g->player_skin;
        if (i > 0) {                                                       /* each bot gets a different style than the player and the other bots */
            for (int tries = 0; tries < 200; tries++) {
                skin = (int)(rng_next(&g->rng) % (uint32_t)skin_count());
                bool clash = false; for (int k = 0; k < i; k++) if (used[k] == skin) clash = true;
                if (!clash) break;
            }
        }
        used[i] = skin;
        const Skin* sk = skin_get(skin);
        bike_reset(b, i, s->pos, s->angle + rng_range(&g->rng, -0.08f, 0.08f), is_human[i], g->level, sk->glow[0], sk->glow[1], sk->glow[2]);
        b->skin = skin;
        if (i > 0) {                                                   /* Moroccan name, never repeated within a round */
            int pick = 0;
            for (int tries = 0; tries < 100; tries++) {
                pick = (int)(rng_next(&name_rng) % (uint32_t)N_BOT_NAMES);
                bool dup = false; for (int k = 1; k < i; k++) if (name_used[k] == pick) dup = true;
                if (!dup) break;
            }
            name_used[i] = pick; snprintf(b->name, sizeof b->name, "%s", BOT_NAMES[pick]);
        }
        b->aggr = rng_range(&g->rng, 0.75f, 1.2f); b->side_pref = (rng_next(&g->rng) & 1) ? 1 : -1;
        b->think_t = rng_range(&g->rng, 0.0f, 0.2f);
    }
    spawn_coins(g);
}

void game_new_round(Game* g) {
    int n = 1 + g->bot_count; if (n > MAX_BIKES) n = MAX_BIKES;
    int idx[MAX_BIKES]; bool human[MAX_BIKES] = { true };
    n = map_pick_spawns(&g->map, n, &g->rng, idx);
    game_new_round_custom(g, n, idx, human);
}

void game_start_match(Game* g) {
    memset(&g->match, 0, sizeof g->match);
    g->match.active = true; g->match.round = 1;
    game_new_round(g);
}
void game_next_round(Game* g) {
    if (!g->match.active || g->match.over || g->match.round >= MATCH_ROUNDS) return;
    g->match.round++;
    game_new_round(g);
}

void game_set_level(Game* g, int level) { g->level = level < 0 ? 0 : (level > 2 ? 2 : level); }

static void kill_bike(Game* g, Bike* b, int hit) {
    b->alive = false; b->death_time = g->now; b->speed = 0;
    if (hit == HIT_ZONE) b->cause = CAUSE_ZONE;
    else if (hit == HIT_WALL || hit == HIT_BORDER) b->cause = CAUSE_WALL;
    else if (hit >= 1 && hit <= MAX_BIKES) {
        int owner = hit - 1;
        if (owner == b->id) b->cause = CAUSE_SELF;
        else { b->cause = CAUSE_TRAIL; b->killer = owner; g->bikes[owner].kills++; if (owner == 0) g->stats.kills++; }
    }
    push_event(g, GE_DEATH, b->id, b->killer, b->cause, b->pos);
}

static void finish_round(Game* g) {
    bool p_alive = g->bikes[0].alive, bots_alive = false;
    for (int i = 1; i < g->n_bikes; i++) if (g->bikes[i].alive) bots_alive = true;
    if (p_alive && !bots_alive)      { g->result = RES_WIN;  g->stats.wins[g->level]++; }
    else if (!p_alive && bots_alive) { g->result = RES_LOSE; g->stats.losses++; }
    else                             { g->result = RES_DRAW; g->stats.draws++; }
    g->stats.rounds++;
    if (g->match.active) {
        if (g->result == RES_WIN) g->match.won++; else if (g->result == RES_LOSE) g->match.lost++; else g->match.drawn++;
        g->match.kills += g->bikes[0].kills;
        if (g->match.round >= MATCH_ROUNDS) g->match.over = true;
    }
    if (g->bikes[0].alive_time > g->stats.best_time) g->stats.best_time = g->bikes[0].alive_time;
    g->state = ST_OVER;
    push_event(g, GE_OVER, 0, -1, g->result, g->bikes[0].pos);
    stats_save(g);
}

void game_step(Game* g, float dt, PlayerCmd pc) {
    if (g->state == ST_OVER) return;
    if (g->state == ST_COUNTDOWN) {
        g->timer -= dt;
        for (int i = 0; i < g->n_bikes; i++) {                    /* still frozen, animation only */
            Bike* b = &g->bikes[i];
            if (b->human) {                                            /* the player can aim before the start */
                if (pc.use_steer) b->angle = wrap_pi(b->angle + clampf(pc.steer, -1.0f, 1.0f) * PLAYER_TURN * dt);
                else { Vec2 d = v2_sub(pc.aim, b->pos);
                    if (v2_len(d) > 12.0f) b->angle = turn_toward(b->angle, atan2f(d.y, d.x), PLAYER_TURN * dt); }
            }
        }
        if (g->timer <= 0) { g->state = ST_PLAY; push_event(g, GE_GO, 0, -1, 0, v2(0, 0)); }
        return;
    }

    g->now += dt; g->grid.now = g->now;
    if (g->now >= ZONE_START) { g->zone = game_zone_at(g, g->now); g->grid.zone = g->zone; g->zone_active = true; }
    for (int i = 0; i < MAX_PADS; i++) if (g->pad_cd[i] > 0) g->pad_cd[i] -= dt;

    Vec2 prev[MAX_BIKES];
    /* 1) decision + movement */
    for (int i = 0; i < g->n_bikes; i++) {
        Bike* b = &g->bikes[i];
        if (!b->alive) continue;
        prev[i] = b->pos;
        float aim = b->angle; bool boost = false, was_boosting = b->boosting; float rate = PLAYER_TURN;
        if (b->human) {
            if (pc.use_steer) {                                          /* analog steering: turn rate scaled by steer, FPS-independent */
                float s = clampf(pc.steer, -1.0f, 1.0f);
                aim = b->angle + (s > 0 ? 0.6f : -0.6f); rate = PLAYER_TURN * fabsf(s);
                if (fabsf(s) < 0.001f) aim = b->angle;
            } else {
                Vec2 d = v2_sub(pc.aim, b->pos);
                aim = (v2_len(d) > 12.0f) ? atan2f(d.y, d.x) : b->angle;
            }
            boost = pc.boost;
        } else {
            b->think_t -= dt;
            if (b->think_t <= 0) { b->think_t = bot_think_interval(b->level); bot_think(g, i); }
            aim = b->target_angle; boost = b->want_boost; rate = bot_turn_rate(b->level);
        }
        bike_update(b, aim, boost, rate, dt);
        if (b->boosting && !was_boosting) push_event(g, GE_BOOST, i, -1, 0, b->pos);
    }

    /* 2) collision (before laying this frame's trail: if two meet head-on, both die) */
    int hit[MAX_BIKES] = { 0 };
    for (int i = 0; i < g->n_bikes; i++) {
        const Bike* b = &g->bikes[i];
        if (!b->alive) continue;
        Vec2 head = v2_add(b->pos, v2_scale(v2_dir(b->angle), 3.0f));
        hit[i] = grid_blocked(&g->grid, head, i, 1);
    }

    /* 3) death / lay trail / pads */
    for (int i = 0; i < g->n_bikes; i++) {
        Bike* b = &g->bikes[i];
        if (!b->alive) continue;
        if (hit[i]) { kill_bike(g, b, hit[i]); bike_trail_add(b, g->now); continue; }
        grid_stamp(&g->grid, prev[i], b->pos, i);
        bike_trail_add(b, g->now);
        for (int p = 0; p < g->map.n_pads; p++) {
            if (g->pad_cd[p] > 0) continue;
            if (v2_dist(b->pos, g->map.pads[p]) < PAD_RADIUS) {
                g->pad_cd[p] = PAD_COOLDOWN; b->pad_boost = PAD_BOOST_TIME;
                b->energy = clampf(b->energy + PAD_ENERGY, 0, ENERGY_MAX);
                push_event(g, GE_PAD, i, p, 0, g->map.pads[p]);
            }
        }
        if (b->human && g->match.active) {                                       /* coins */
            for (int k = 0; k < MAX_COINS; k++) {
                if (!g->coins[k].active || v2_dist(b->pos, g->coins[k].pos) >= COIN_RADIUS) continue;
                g->coins[k].active = false;
                if (g->match.coins < MATCH_COIN_CAP) { g->match.coins++; push_event(g, GE_COIN, i, k, g->match.coins, g->coins[k].pos); }
                if (g->match.coins >= MATCH_COIN_CAP) for (int q = 0; q < MAX_COINS; q++) g->coins[q].active = false;   /* cap reached: no coins left */
            }
        }
    }

    /* 4) a dead bike's trail vanishes, and old trail expires */
    for (int i = 0; i < g->n_bikes; i++) {
        Bike* b = &g->bikes[i];
        bike_trail_expire(b, g->now);
#if DEREZ_ON_DEATH
        if (!b->alive && !b->derezzed && g->now - b->death_time >= DEREZ_DELAY) {
            for (int k = 0; k < b->tr_n; k++) grid_unstamp(&g->grid, bike_trail_at(b, k)->p, i);
            b->derezzed = true; push_event(g, GE_DEREZ, i, -1, 0, b->pos);
        }
#endif
    }

    /* 5) end of round */
    if (!g->ending) {
        bool bots_alive = false;
        for (int i = 1; i < g->n_bikes; i++) if (g->bikes[i].alive) bots_alive = true;
        if (!g->bikes[0].alive || !bots_alive || g->now >= ROUND_MAX_TIME) { g->ending = true; g->end_timer = END_DELAY; }
    } else {
        g->end_timer -= dt;
        if (g->end_timer <= 0) finish_round(g);
    }
}

/* ---- scores.txt: so your win totals are kept after closing the game ---- */
void stats_load(Game* g) {
    FILE* f = fopen(g->scores_path, "r");
    if (!f) return;
    Stats s; memset(&s, 0, sizeof s);
    int n = fscanf(f, "%d %d %d %d %d %d %d %f", &s.wins[0], &s.wins[1], &s.wins[2], &s.losses, &s.draws, &s.kills, &s.rounds, &s.best_time);
    fclose(f);
    if (n == 8) g->stats = s;
}
void stats_save(const Game* g) {
    FILE* f = fopen(g->scores_path, "w");
    if (!f) return;
    const Stats* s = &g->stats;
    fprintf(f, "%d %d %d %d %d %d %d %.2f\n", s->wins[0], s->wins[1], s->wins[2], s->losses, s->draws, s->kills, s->rounds, s->best_time);
    fclose(f);
}

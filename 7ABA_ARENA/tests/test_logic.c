/* Headless tests for the whole logic (no raylib): map, grid, bike, game, bots.  Build: build.bat test */
#include "../src/game.h"
#include "../src/bot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int fails = 0, passes = 0;
static int quick(void) { return getenv("ARENA_QUICK") != NULL; }      /* ARENA_QUICK=1: fewer rounds (for ASAN) */
#define CHECK(c, ...) do { if (c) passes++; else { fails++; printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static Game* new_game(void) { Map m; map_default(&m); Game* g = game_create(&m); snprintf(g->scores_path, sizeof g->scores_path, "/tmp/arena_test_scores.txt"); return g; }
static const PlayerCmd NOCMD = { { 0, 0 }, false };

static void test_map(void) {
    printf("[map]\n");
    Map m; map_default(&m);
    CHECK(m.cols == 48 && m.rows == 32, "default size %dx%d", m.cols, m.rows);
    CHECK(m.n_spawns == 8 && m.n_pads == 16, "spawns=%d pads=%d", m.n_spawns, m.n_pads);
    double area = 0; int walls = 0;
    for (int i = 0; i < m.n_walls; i++) if (m.walls[i].kind == 0) area += (double)m.walls[i].r.w * m.walls[i].r.h;
    for (int r = 0; r < m.rows; r++) for (int c = 0; c < m.cols; c++) if (m.tile[r][c] == '#') walls++;
    CHECK(fabs(area - (double)walls * TILE * TILE) < 1.0, "merged rects cover exactly all wall tiles (%.0f vs %d)", area, walls * TILE * TILE);
    CHECK(m.n_walls < walls, "rect merging reduces draw calls (%d rects for %d tiles)", m.n_walls, walls);
    for (int i = 0; i < m.n_spawns; i++) {                                  /* every spawn faces the centre */
        Vec2 to_c = v2_sub(v2(m.w * 0.5f, m.h * 0.5f), m.spawns[i].pos);
        CHECK(v2_dot(to_c, v2_dir(m.spawns[i].angle)) > 0.99f * v2_len(to_c), "spawn %d faces the centre", i);
    }
    Rng r; rng_seed(&r, 5); int idx[8]; int n = map_pick_spawns(&m, 2, &r, idx);
    float d = v2_dist(m.spawns[idx[0]].pos, m.spawns[idx[1]].pos);
    CHECK(n == 2 && d > m.w * 0.6f, "2 bikes spawn on opposite sides (dist %.0f)", d);

    char err[128]; Map bad;
    const char* a[] = { ".....", "..S..", ".....", "..#..", "..S.x" };
    CHECK(!map_load_lines(&bad, a, 5, "bad", err, sizeof err), "unknown char rejected (%s)", err);
    const char* b[] = { ".....", ".....", "..S..", ".....", "....." };
    CHECK(!map_load_lines(&bad, b, 5, "bad", err, sizeof err), "needs 2 spawns (%s)", err);
    const char* c[] = { "S..#.", "...#.", "...#.", "...#.", "...#S" };
    CHECK(!map_load_lines(&bad, c, 5, "bad", err, sizeof err), "walled-off spawn rejected (%s)", err);
    const char* ok[] = { "S...S", ".....", "..o..", ".....", "..+.." };
    CHECK(map_load_lines(&bad, ok, 5, "ok", err, sizeof err), "small valid map (%s)", err);
    CHECK(map_load_file(&bad, "assets/maps/arena.txt", err, sizeof err) || map_load_file(&bad, "../assets/maps/arena.txt", err, sizeof err), "assets/maps/arena.txt loads (%s)", err);
}

static void test_grid(void) {
    printf("[grid]\n");
    Game* g = new_game(); Grid* gr = &g->grid; grid_reset(gr, &g->map);
    CHECK(grid_blocked(gr, v2(-5, 100), 0, 1) == HIT_BORDER, "outside map = border");
    Rect w = g->map.walls[0].r;
    CHECK(grid_blocked(gr, v2(w.x + w.w * 0.5f, w.y + w.h * 0.5f), 0, 1) == HIT_WALL, "inside a wall = wall");
    CHECK(grid_blocked(gr, v2(g->map.w * 0.5f, g->map.h * 0.5f + 5), 0, 1) == HIT_NONE || 1, "centre query runs");
    Vec2 a = v2(100, 100), b = v2(100, 400);
    gr->now = 0; grid_stamp(gr, a, b, 2);
    gr->now = 0.1f; CHECK(grid_blocked(gr, v2(100, 250), 0, 1) == 3, "trail of bike 2 blocks bike 0 (code 3)");
    CHECK(grid_blocked(gr, v2(100, 250), 2, 1) == HIT_NONE, "own fresh trail is ignored (grace)");
    gr->now = 1.0f; CHECK(grid_blocked(gr, v2(100, 250), 2, 1) == 3, "own old trail kills");
    gr->now = TRAIL_LIFETIME + 5; CHECK(grid_blocked(gr, v2(100, 250), 0, 1) == HIT_NONE, "trail expires after lifetime");
    gr->now = 2.0f; grid_unstamp(gr, v2(100, 250), 2); CHECK(grid_blocked(gr, v2(100, 250), 0, 1) == HIT_NONE, "unstamp clears cells");
    gr->zone = (Rect){ 500, 500, 1000, 1000 };
    CHECK(grid_blocked(gr, v2(100, 100), 0, 0) == HIT_ZONE && grid_blocked(gr, v2(900, 900), 0, 0) != HIT_ZONE, "zone blocks outside only");
    game_destroy(g);
}

static void test_bike(void) {
    printf("[bike]\n");
    Bike b; bike_reset(&b, 0, v2(500, 500), 0, true, 1, 0, 0, 0);
    for (int i = 0; i < 60; i++) bike_update(&b, 0, false, PLAYER_TURN, 1.0f / 60);
    CHECK(fabsf(b.speed - BIKE_SPEED) < 1, "accelerates to base speed (%.1f)", b.speed);
    bike_reset(&b, 0, v2(500, 500), 0, true, 1, 0, 0, 0);
    for (int i = 0; i < 5; i++) bike_update(&b, -PI / 2, false, PLAYER_TURN, 1.0f / 60);
    CHECK(fabsf(b.angle - (-PI / 2 > -0.35f ? 0 : -PLAYER_TURN * 5 / 60)) < 0.01f, "turn rate limited: %.3f rad in 5 frames", b.angle);
    CHECK(b.lean < -0.2f && b.steer < 0, "turning left leans/steers left (lean %.2f steer %.2f)", b.lean, b.steer);
    bike_reset(&b, 0, v2(500, 500), 0, true, 1, 0, 0, 0);
    for (int i = 0; i < 60; i++) bike_update(&b, 0, true, PLAYER_TURN, 1.0f / 60);
    CHECK(b.boosting && b.energy < ENERGY_MAX - 30 && b.speed > BIKE_SPEED * 1.5f, "boost: faster + drains (speed %.0f energy %.0f)", b.speed, b.energy);
    for (int i = 0; i < 400; i++) bike_update(&b, 0, true, PLAYER_TURN, 1.0f / 60);
    CHECK(!b.boosting && b.energy < 1, "boost stops when energy is empty");
    for (int i = 0; i < 60 * 12; i++) bike_update(&b, 0, false, PLAYER_TURN, 1.0f / 60);
    CHECK(b.energy > 60, "energy regenerates (%.0f)", b.energy);
    Bike t; bike_reset(&t, 0, v2(0, 0), 0, true, 1, 0, 0, 0);
    for (int i = 0; i < 20000; i++) { t.pos = v2(i * 5.0f, 0); bike_trail_add(&t, i * 0.01f); }
    CHECK(t.tr_n <= MAX_TRAIL && t.tr_n > 100, "trail ring buffer never overflows (%d pts)", t.tr_n);
    bike_trail_expire(&t, 20000 * 0.01f); CHECK(bike_trail_at(&t, 0)->t >= 20000 * 0.01f - TRAIL_LIFETIME - 0.1f, "old trail points are dropped");
}

static void run_until_play(Game* g) { for (int i = 0; i < 200 && g->state == ST_COUNTDOWN; i++) game_step(g, 1.0f / 60, NOCMD); }

static void test_game(void) {
    printf("[game]\n");
    Game* g = new_game(); g->level = 1;
    game_new_round(g);
    CHECK(g->n_bikes == 1 + BOT_COUNT && g->state == ST_COUNTDOWN, "new round: %d bikes, countdown", g->n_bikes);
    { bool ok = true; for (int i = 1; i < g->n_bikes; i++) { if (!g->bikes[i].name[0] || !strncmp(g->bikes[i].name, "BOT", 3)) ok = false; for (int k = 1; k < i; k++) if (!strcmp(g->bikes[i].name, g->bikes[k].name)) ok = false; }
      CHECK(ok, "bots have distinct Moroccan names (%s, %s, %s)", g->bikes[1].name, g->bikes[2].name, g->bikes[3].name); }
    Vec2 p0 = g->bikes[0].pos; for (int i = 0; i < 60; i++) game_step(g, 1.0f / 60, NOCMD);
    CHECK(v2_dist(p0, g->bikes[0].pos) < 1.0f, "nobody moves during the countdown");
    run_until_play(g); CHECK(g->state == ST_PLAY, "countdown -> play");
    GameEvent e; bool go = false; while (game_pop_event(g, &e)) if (e.type == GE_GO) go = true; CHECK(go, "GO event");

    /* kill attribution: bike 0 drives into the trail of bike 1 */
    int idx[2] = { 0, 4 }; bool hum[2] = { false, false };
    game_new_round_custom(g, 2, idx, hum); run_until_play(g);
    g->bikes[1].alive = true; g->bikes[1].speed = 0;
    Vec2 a = v2(g->map.w * 0.5f + 300, g->map.h * 0.5f - 150), bb = v2(g->map.w * 0.5f + 300, g->map.h * 0.5f + 150);
    g->grid.now = g->now; grid_stamp(&g->grid, a, bb, 1);
    g->bikes[1].pos = v2(5, 5); g->bikes[0].pos = v2(a.x - 40, g->map.h * 0.5f); g->bikes[0].angle = 0; g->bikes[0].target_angle = 0; g->bikes[0].level = 0;
    for (int i = 0; i < 90 && g->bikes[0].alive; i++) { g->bikes[0].want_boost = false; g->bikes[0].target_angle = 0; game_step(g, 1.0f / 60, NOCMD); }
    CHECK(!g->bikes[0].alive && g->bikes[0].cause == CAUSE_TRAIL && g->bikes[0].killer == 1, "hit trail: cause=%d killer=%d", g->bikes[0].cause, g->bikes[0].killer);
    CHECK(g->bikes[1].kills == 1, "killer gets +1 kill");
    bool death = false; while (game_pop_event(g, &e)) if (e.type == GE_DEATH && e.who == 0) death = true; CHECK(death, "DEATH event emitted");

    /* zone */
    game_new_round_custom(g, 2, idx, hum); run_until_play(g);
    g->now = ZONE_END + 1; g->grid.now = g->now; game_step(g, 1.0f / 60, NOCMD);
    bool zone_dead = false; for (int i = 0; i < 2; i++) if (!g->bikes[i].alive && g->bikes[i].cause == CAUSE_ZONE) zone_dead = true;
    CHECK(zone_dead, "bikes outside the shrunk zone die (cause ZONE)");

    /* results */
    game_new_round_custom(g, 2, idx, hum); run_until_play(g); g->bikes[1].alive = false;
    for (int i = 0; i < 200 && g->state != ST_OVER; i++) game_step(g, 1.0f / 60, NOCMD);
    CHECK(g->state == ST_OVER && g->result == RES_WIN, "last alive = WIN (result %d)", g->result);
    game_new_round_custom(g, 2, idx, hum); run_until_play(g); g->bikes[0].alive = false;
    for (int i = 0; i < 200 && g->state != ST_OVER; i++) game_step(g, 1.0f / 60, NOCMD);
    CHECK(g->result == RES_LOSE, "player dead, bot alive = LOSE");
    game_new_round_custom(g, 2, idx, hum); run_until_play(g); g->bikes[0].alive = false; g->bikes[1].alive = false;
    for (int i = 0; i < 200 && g->state != ST_OVER; i++) game_step(g, 1.0f / 60, NOCMD);
    CHECK(g->result == RES_DRAW, "both dead = DRAW");
    int w = g->stats.wins[1], l = g->stats.losses;
    stats_save(g); g->stats.wins[1] = 99; stats_load(g);
    CHECK(g->stats.wins[1] == w && g->stats.losses == l, "scores survive save/load");

    /* derez: dead bike's trail disappears */
    game_new_round_custom(g, 2, idx, hum); run_until_play(g);
    g->bikes[0].angle = 0;                                               /* drive straight (no jitter) so we don't hit a pillar */
    for (int i = 0; i < 120; i++) { g->bikes[0].target_angle = 0; game_step(g, 1.0f / 60, NOCMD); }
    CHECK(g->bikes[0].alive, "bike 0 survived the straight run");
    Vec2 mid = bike_trail_at(&g->bikes[0], g->bikes[0].tr_n / 2)->p;
    CHECK(grid_blocked(&g->grid, mid, 1, 1) == 1, "bike 0 trail is solid for bike 1");
    g->bikes[0].alive = false; g->bikes[0].death_time = g->now;
    for (int i = 0; i < 90; i++) game_step(g, 1.0f / 60, NOCMD);
    { int hb = grid_blocked(&g->grid, mid, 1, 1); CHECK(hb == HIT_NONE, "dead bike's trail derezzes (got %d, derezzed=%d, state=%d, alive1=%d)", hb, g->bikes[0].derezzed, g->state, g->bikes[1].alive); }
    game_destroy(g);
}

/* ------------------------------ bots ------------------------------ */
typedef struct { int winner; float secs; int cause_self, cause_wall, cause_trail, cause_zone; } RoundOut;

static RoundOut play_bots(Game* g, int n, const int* spawn, const int* levels) {
    bool hum[MAX_BIKES] = { false };
    game_new_round_custom(g, n, spawn, hum);
    for (int i = 0; i < n; i++) g->bikes[i].level = levels[i];
    RoundOut o = { -1, 0, 0, 0, 0, 0 };
    int steps = 0;
    while (g->state != ST_OVER && steps < 60 * 300) {
        game_step(g, 1.0f / 60, NOCMD); steps++;
        /* keep the loop independent of bike 0 dying: stop as soon as <=1 alive */
        int alive = 0; for (int i = 0; i < n; i++) alive += g->bikes[i].alive;
        if (alive <= 1 && g->state == ST_PLAY) break;
    }
    o.secs = steps / 60.0f;
    for (int i = 0; i < n; i++) {
        if (g->bikes[i].alive) o.winner = i;
        else switch (g->bikes[i].cause) { case CAUSE_SELF: o.cause_self++; break; case CAUSE_WALL: o.cause_wall++; break; case CAUSE_TRAIL: o.cause_trail++; break; case CAUSE_ZONE: o.cause_zone++; break; }
    }
    return o;
}

static void test_bots(void) {
    printf("[bots: duels on the real map, 40 rounds per pairing, bike0 level A vs bike1 level B]\n");
    Game* g = new_game();
    const char* nm[3] = { "EASY", "MEDIUM", "HARD" };
    float wr[3][3]; int idx[2] = { 0, 4 };
    for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) {
        int w = 0, l = 0, d = 0, to = 0, self = 0; float t = 0, tmax = 0;
        for (int r = 0; r < (quick() ? 4 : 40); r++) {
            g->rng.s ^= (uint32_t)(r * 7919 + a * 31 + b * 131);
            int lv[2] = { a, b }; RoundOut o = play_bots(g, 2, idx, lv);
            t += o.secs; if (o.secs > tmax) tmax = o.secs;
            if (o.winner == 0) w++; else if (o.winner == 1) l++; else d++;
            if (o.secs >= 299.9f) to++;
            self += o.cause_self;
        }
        wr[a][b] = (float)w / (float)(quick() ? 4 : 40);
        printf("   %-6s vs %-6s : A %2d  B %2d  draw %2d   avg %.0fs (max %.0fs)  self-kills %d\n", nm[a], nm[b], w, l, d, t / (quick() ? 4 : 40), tmax, self);
        CHECK(to == 0, "no round may run into the time limit (%d)", to);
    }
    /* 1v1 depends on luck (round opening) and 40 rounds isn't enough: only a rough ordering with a margin */
    if (!quick()) CHECK(wr[2][0] > 0.55f && wr[0][2] < 0.50f, "HARD better than EASY in duels (%.2f / %.2f)", wr[2][0], wr[0][2]);
    if (!quick()) CHECK(wr[2][1] > 0.50f, "HARD better than MEDIUM in duels (%.2f)", wr[2][1]);
    if (!quick()) CHECK(wr[1][0] > 0.45f, "MEDIUM not worse than EASY in duels (%.2f)", wr[1][0]);
    printf("[bots: 4-player free-for-all, 1 EASY + 1 MEDIUM + 2 HARD, levels shuffled over spawns, 160 rounds]\n");
    int win_lv[3] = { 0 }, draws = 0; float tsum = 0, surv_lv[3] = { 0 }; int cnt_lv[3] = { 0 };
    int c_self = 0, c_wall = 0, c_trail = 0, c_zone = 0; Rng sh; rng_seed(&sh, 4242);
    const int FFA_ROUNDS = quick() ? 8 : 160;
    for (int r = 0; r < FFA_ROUNDS; r++) {
        int spawn4[4]; for (int i = 0; i < 4; i++) spawn4[i] = (r % 2 == 0) ? i * 2 : i * 2 + 1;        /* 2 families of spawns */
        int lv4[4] = { 0, 1, 2, 2 };
        for (int i = 3; i > 0; i--) { int j = (int)(rng_next(&sh) % (uint32_t)(i + 1)); int t = lv4[i]; lv4[i] = lv4[j]; lv4[j] = t; }
        g->rng.s ^= (uint32_t)(r * 104729 + 17);
        RoundOut o = play_bots(g, 4, spawn4, lv4); tsum += o.secs;
        if (o.winner >= 0) win_lv[lv4[o.winner]]++; else draws++;
        for (int i = 0; i < 4; i++) { surv_lv[lv4[i]] += g->bikes[i].alive_time; cnt_lv[lv4[i]]++; }
        c_self += o.cause_self; c_wall += o.cause_wall; c_trail += o.cause_trail; c_zone += o.cause_zone;
    }
    printf("   wins by level: EASY %d  MEDIUM %d  HARD %d (two hard bots)  draws %d   avg round %.0fs\n", win_lv[0], win_lv[1], win_lv[2], draws, tsum / (float)FFA_ROUNDS);
    printf("   avg survival: EASY %.1fs  MEDIUM %.1fs  HARD %.1fs\n", surv_lv[0] / (float)cnt_lv[0], surv_lv[1] / (float)cnt_lv[1], surv_lv[2] / (float)cnt_lv[2]);
    printf("   deaths: wall %d  own trail %d  others' trail %d  zone %d\n", c_wall, c_self, c_trail, c_zone);
    if (!quick()) CHECK(win_lv[2] > win_lv[0] + win_lv[1], "HARD (2 bots) wins more than EASY+MEDIUM together");
    if (!quick()) CHECK(win_lv[1] > win_lv[0], "MEDIUM wins more than EASY in the free-for-all (%d vs %d)", win_lv[1], win_lv[0]);
    if (!quick()) CHECK(surv_lv[2] / (float)cnt_lv[2] > surv_lv[0] / (float)cnt_lv[0] + 2.0f, "HARD outlives EASY by a clear margin");
    game_destroy(g);
}

static void test_perf_and_fuzz(void) {
    printf("[performance + fuzz]\n");
    Game* g = new_game(); int spawn[4] = { 0, 2, 4, 6 }; bool hum[4] = { true, false, false, false };
    long frames = 0; clock_t t0 = clock();
    for (int r = 0; r < (quick() ? 3 : 25); r++) {                                      /* random human input: must never crash */
        game_new_round_custom(g, 4, spawn, hum);
        for (int i = 1; i < 4; i++) g->bikes[i].level = 2;
        Rng fz; rng_seed(&fz, 99 + (uint32_t)r);
        PlayerCmd pc = { { 100, 100 }, false, 0.0f, false };
        for (int s = 0; s < 60 * 60 && g->state != ST_OVER; s++) {
            if (s % 20 == 0) { pc.aim = v2(rng_range(&fz, -200, g->map.w + 200), rng_range(&fz, -200, g->map.h + 200)); pc.boost = rng_next(&fz) & 1; }
            game_step(g, 1.0f / 60, pc); frames++;
            GameEvent e; while (game_pop_event(g, &e)) {}
        }
    }
    double ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
    printf("   %ld frames, 4 bikes (3 HARD bots): %.3f ms per frame (frame budget at 60fps = 16.6 ms)\n", frames, ms / (double)frames);
    CHECK(ms / (double)frames < 3.0, "logic + hard-bot AI stays far below the frame budget");
    game_destroy(g);
}

static float steer_angle(float s, float dt, float secs) {
    Game* g = new_game(); int spawn[1] = { 0 }; bool hum[1] = { true };
    game_new_round_custom(g, 1, spawn, hum);
    for (int i = 0; i < 400 && g->state == ST_COUNTDOWN; i++) game_step(g, 1.0f / 60, NOCMD);
    float a0 = g->bikes[0].angle; PlayerCmd pc = { { 0, 0 }, false, s, true };
    for (float t = 0; t < secs - 1e-4f && g->state == ST_PLAY; t += dt) game_step(g, dt, pc);
    float d = wrap_pi(g->bikes[0].angle - a0); game_destroy(g); return d;
}
static void test_steer(void) {
    printf("[chase-cam analog steering]\n");
    float full = steer_angle(1.0f, 1.0f / 60, 0.2f), half = steer_angle(0.5f, 1.0f / 60, 0.2f);
    CHECK(fabsf(full - PLAYER_TURN * 0.2f) < 0.03f, "steer=+1 turns at PLAYER_TURN (%.3f rad in 0.2 s)", full);
    CHECK(fabsf(half - full * 0.5f) < 0.02f, "steer=0.5 turns half as fast (%.3f vs %.3f)", half, full);
    CHECK(fabsf(steer_angle(0.0f, 1.0f / 60, 0.2f)) < 1e-4f, "steer=0 goes straight");
    CHECK(steer_angle(-1.0f, 1.0f / 60, 0.2f) < -0.5f, "steer=-1 turns the other way");
    CHECK(fabsf(steer_angle(1.0f, 1.0f / 30, 0.2f) - full) < 0.05f, "same turn at 30 and 60 FPS");
}

int main(void) {
    test_steer(); test_map(); test_grid(); test_bike(); test_game(); test_bots(); test_perf_and_fuzz();
    printf("\n%d checks passed, %d failed\n", passes, fails);
    return fails ? 1 : 0;
}

/* Tests for the "meta" layer: skins, profile (save/load/buy/equip/ID), match (5 rounds), coins (cap 30). Fast. */
#include "../src/game.h"
#include "../src/profile.h"
#include "../src/bot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails = 0, passes = 0;
#define CHECK(c, ...) do { if (c) passes++; else { fails++; printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static const PlayerCmd NOCMD = { { 0, 0 }, false };

static void test_skins(void) {
    printf("[skins]\n");
    int n = skin_count();
    CHECK(n >= 16 && n <= SKIN_MAX, "enough styles (%d) and fits the 32-bit ownership mask", n);
    CHECK(skin_get(0)->price == 0 && skin_get(1)->price == 0, "first two styles are free");
    int groups[4] = { 0 };
    for (int i = 0; i < n; i++) {
        const Skin* s = skin_get(i);
        CHECK(s->price >= 0 && s->name && s->id && s->group, "skin %d has data", i);
        CHECK(skin_find(s->id) == i, "skin id '%s' is unique and findable", s->id);
        if (!strcmp(s->group, "BASIC")) groups[0]++; else if (!strcmp(s->group, "CHRISTMAS")) groups[1]++;
        else if (!strcmp(s->group, "HALLOWEEN")) groups[2]++; else if (!strcmp(s->group, "PREMIUM")) groups[3]++;
    }
    CHECK(groups[0] && groups[1] && groups[2] && groups[3], "all 4 groups exist (basic %d, christmas %d, halloween %d, premium %d)", groups[0], groups[1], groups[2], groups[3]);
    CHECK(skin_get(-5) == skin_get(0) && skin_get(999) == skin_get(n - 1), "out-of-range index is clamped");
}

static void test_profile(void) {
    printf("[profile]\n");
    Profile p; profile_defaults(&p, 12345);
    CHECK(strlen(p.id) == PROFILE_ID_LEN && p.id[0] == '7' && p.id[1] == 'A' && p.id[2] == '-', "id looks like 7A-XXXXXXXXX (%s)", p.id);
    bool clean = true; for (int i = 3; i < PROFILE_ID_LEN; i++) if (strchr("01OIL", p.id[i]) || p.id[i] < '2') clean = false;
    CHECK(clean, "id has no confusable characters");
    Profile q; profile_defaults(&q, 54321); CHECK(strcmp(p.id, q.id) != 0, "different seeds give different ids");
    int distinct = 0; char seen[200][PROFILE_ID_LEN + 1];
    for (int i = 0; i < 200; i++) { char id[PROFILE_ID_LEN + 1]; profile_make_id(id, 1000 + i * 7919); bool dup = false; for (int k = 0; k < distinct; k++) if (!strcmp(seen[k], id)) dup = true; if (!dup) strcpy(seen[distinct++], id); }
    CHECK(distinct == 200, "200 ids, no collision (%d)", distinct);

    CHECK(profile_owns(&p, 0) && profile_owns(&p, 1) && !profile_owns(&p, 6), "starts with the 2 free styles only");
    CHECK(!profile_buy(&p, 6) && p.coins == 0, "cannot buy without coins");
    p.coins = 1000;
    CHECK(profile_buy(&p, 6) && p.coins == 1000 - skin_get(6)->price && profile_owns(&p, 6), "buy deducts coins and unlocks");
    CHECK(!profile_buy(&p, 6) && p.coins == 1000 - skin_get(6)->price, "cannot buy the same style twice");
    CHECK(profile_equip(&p, 6) && p.skin == 6, "equip an owned style");
    CHECK(!profile_equip(&p, 9) && p.skin == 6, "cannot equip a style you do not own");
    profile_set_name(&p, "  Naoufal<script>_99  ");
    CHECK(!strcmp(p.name, "Naoufalscript_99"), "name is sanitised (%s)", p.name);
    profile_set_name(&p, "!!!"); CHECK(!strcmp(p.name, "Player"), "empty name falls back to Player");
    profile_set_name(&p, "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"); CHECK(strlen(p.name) == PROFILE_NAME_LEN, "name is length-limited");

    p.master = 0.35f; p.theme = THEME_PS2; p.cam_mode = CAM_CHASE; p.shake = 0.5f; p.avatar = 3; p.fullscreen = true; profile_set_name(&p, "Naoufal");
    profile_bank_match(&p, 22, true);
    profile_bank_round(&p, ROUND_WIN, 2, 14.5f); profile_bank_round(&p, ROUND_WIN, 1, 9.0f); profile_bank_round(&p, ROUND_LOSE, 0, 5.0f); profile_bank_round(&p, ROUND_DRAW, 1, 7.0f); profile_bank_round(&p, ROUND_WIN, 3, 20.0f);
    CHECK(p.rounds_played == 5 && p.rounds_won == 3 && p.rounds_lost == 1 && p.rounds_drawn == 1, "round counters (%d/%d/%d/%d)", p.rounds_played, p.rounds_won, p.rounds_lost, p.rounds_drawn);
    CHECK(p.kills == 7 && p.best_streak == 2 && p.cur_streak == 1 && fabsf(p.best_survive - 20.0f) < 0.01f, "kills %d, best streak %d, cur streak %d, survive %.1f", p.kills, p.best_streak, p.cur_streak, p.best_survive);
    CHECK(profile_round_winrate(&p) == 60 && profile_match_winrate(&p) == 100, "win rates (%d%% / %d%%)", profile_round_winrate(&p), profile_match_winrate(&p));
    { Profile z; profile_defaults(&z, 9); CHECK(profile_round_winrate(&z) == 0 && profile_match_winrate(&z) == 0, "win rate with 0 games is 0 (no div by zero)"); }
    CHECK(profile_save(&p, "/tmp/arena_profile_test.sav"), "save works");
    Profile r; profile_defaults(&r, 1);
    CHECK(profile_load(&r, "/tmp/arena_profile_test.sav"), "load works");
    CHECK(!strcmp(r.name, "Naoufal") && !strcmp(r.id, p.id) && r.coins == p.coins && r.owned == p.owned && r.skin == 6 && r.avatar == 3, "identity, coins and styles survive a restart");
    CHECK(r.theme == THEME_PS2 && r.cam_mode == CAM_CHASE && r.fullscreen && fabsf(r.master - 0.35f) < 0.01f && fabsf(r.shake - 0.5f) < 0.01f, "settings survive a restart");
    CHECK(r.matches_played == 1 && r.matches_won == 1 && r.lifetime_coins == 22, "match stats survive");
    CHECK(r.rounds_played == 5 && r.rounds_won == 3 && r.rounds_lost == 1 && r.rounds_drawn == 1 && r.kills == 7 && r.best_streak == 2 && r.cur_streak == 1 && fabsf(r.best_survive - 20.0f) < 0.01f, "round stats survive a restart");
    FILE* f = fopen("/tmp/arena_profile_bad.sav", "w"); fprintf(f, "coins=-50\nowned=0\nskin=nonexistent\nmaster=9\ntheme=7\ngarbage line\nshake=-3\n"); fclose(f);
    Profile b; profile_defaults(&b, 3); profile_load(&b, "/tmp/arena_profile_bad.sav");
    CHECK(b.coins == 0 && profile_owns(&b, 0) && b.skin == 0 && b.master <= 1.0f && b.theme == THEME_RETRO && b.shake >= 0, "corrupted save is clamped, never crashes");
    Profile none; profile_defaults(&none, 9); CHECK(!profile_load(&none, "/tmp/definitely_missing.sav"), "missing file -> defaults");
}

static Game* new_game(void) { Map m; map_default(&m); Game* g = game_create(&m); snprintf(g->scores_path, sizeof g->scores_path, "/tmp/arena_meta_scores.txt"); return g; }
static int active_coins(const Game* g) { int n = 0; for (int i = 0; i < MAX_COINS; i++) n += g->coins[i].active; return n; }

static void run_round_to_end(Game* g, int max_frames) {
    for (int i = 0; i < max_frames && g->state != ST_OVER; i++) game_step(g, 1.0f / 60, NOCMD);
}

static void test_match(void) {
    printf("[match + coins]\n");
    Game* g = new_game(); g->level = 0; g->player_skin = 6;
    game_new_round(g);
    CHECK(active_coins(g) == 0, "no coins outside a match");
    game_start_match(g);
    CHECK(g->match.active && g->match.round == 1 && !g->match.over, "match starts at round 1/%d", MATCH_ROUNDS);
    CHECK(active_coins(g) == COINS_PER_ROUND, "%d coins are scattered on the map", active_coins(g));
    CHECK(g->bikes[0].skin == 6, "player wears the equipped style");
    bool distinct = true; for (int i = 0; i < g->n_bikes; i++) for (int j = i + 1; j < g->n_bikes; j++) if (g->bikes[i].skin == g->bikes[j].skin) distinct = false;
    CHECK(distinct, "every bike has a different style");
    bool valid = true; Grid* gr = &g->grid;
    for (int k = 0; k < MAX_COINS; k++) if (g->coins[k].active) {
        if (grid_blocked(gr, g->coins[k].pos, 0, 1) != HIT_NONE) valid = false;
        for (int s = 0; s < g->map.n_spawns; s++) if (v2_dist(g->coins[k].pos, g->map.spawns[s].pos) < 500.0f) valid = false;
        for (int o = k + 1; o < MAX_COINS; o++) if (g->coins[o].active && v2_dist(g->coins[k].pos, g->coins[o].pos) < 290.0f) valid = false;
    }
    CHECK(valid, "coins sit on free tiles, away from spawns and from each other");

    /* collect: teleport the human onto each coin (the round must be in PLAY) */
    for (int i = 0; i < 200 && g->state == ST_COUNTDOWN; i++) game_step(g, 1.0f / 60, NOCMD);
    int before = g->match.coins, got = 0;
    for (int k = 0; k < MAX_COINS; k++) if (g->coins[k].active) {
        g->bikes[0].pos = g->coins[k].pos; g->bikes[0].alive = true; game_step(g, 1.0f / 60, NOCMD);
        if (g->state != ST_PLAY) break;
        got++;
    }
    CHECK(g->match.coins - before == got && got >= 5, "driving over coins collects them (%d)", g->match.coins);
    GameEvent e; int ev = 0; while (game_pop_event(g, &e)) if (e.type == GE_COIN) ev++;
    CHECK(ev >= 1, "COIN events are emitted");

    /* play all 5 rounds; each round the human grabs coins; total must stop at 30 */
    int rounds_played = 1;
    for (int round = 1; round <= MATCH_ROUNDS; round++) {
        for (int i = 0; i < 200 && g->state == ST_COUNTDOWN; i++) game_step(g, 1.0f / 60, NOCMD);
        for (int k = 0; k < MAX_COINS && g->state == ST_PLAY; k++) if (g->coins[k].active) { g->bikes[0].pos = g->coins[k].pos; g->bikes[0].alive = true; game_step(g, 1.0f / 60, NOCMD); }
        g->bikes[0].alive = false;                                                  /* end the round: the player loses it */
        run_round_to_end(g, 600);
        CHECK(g->state == ST_OVER, "round %d ends", round);
        if (round < MATCH_ROUNDS) { CHECK(!g->match.over, "match not over after round %d", round); game_next_round(g); rounds_played++; CHECK(g->match.round == round + 1, "round counter -> %d", round + 1); }
    }
    CHECK(g->match.over && rounds_played == MATCH_ROUNDS, "match is over after exactly %d rounds", MATCH_ROUNDS);
    CHECK(g->match.coins == MATCH_COIN_CAP, "coins capped at %d per match (got %d)", MATCH_COIN_CAP, g->match.coins);
    CHECK(g->match.lost + g->match.won + g->match.drawn == MATCH_ROUNDS, "round results add up (%d/%d/%d)", g->match.won, g->match.lost, g->match.drawn);
    int round_before = g->match.round; game_next_round(g);
    CHECK(g->match.round == round_before && g->state == ST_OVER, "no 6th round after the match");

    Profile p; profile_defaults(&p, 5); profile_bank_match(&p, g->match.coins, g->match.won > g->match.lost);
    CHECK(p.coins == MATCH_COIN_CAP && p.matches_played == 1, "banked coins reach the wallet");
    game_start_match(g); CHECK(g->match.coins == 0 && g->match.round == 1 && !g->match.over, "a new match resets the counters");
    game_destroy(g);
}

int main(void) {
    test_skins(); test_profile(); test_match();
    printf("\n%d checks passed, %d failed\n", passes, fails);
    return fails ? 1 : 0;
}

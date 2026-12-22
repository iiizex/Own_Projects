#include "../src/game.h"
#include "../src/bot.h"
#include <stdio.h>
#include <stdlib.h>
void bot_tune(int level, float think, float turn, float horizon, float fan, int ncand, int flood, int voronoi, int boost, float aggr);

static Game* G;
static int causes[3][5];   /* [level][cause] */
static int duel(int la, int lb, int rounds, int* draws) {            /* returns wins of A (swaps sides every round) */
    int idx[2] = { 0, 4 }, w = 0; *draws = 0; bool hum[2] = { false, false };
    for (int r = 0; r < rounds; r++) {
        G->rng.s ^= (uint32_t)(r * 7919 + 13);
        game_new_round_custom(G, 2, idx, hum);
        int swap = r & 1; G->bikes[0].level = swap ? lb : la; G->bikes[1].level = swap ? la : lb;
        int steps = 0; while (G->state != ST_OVER && steps < 60 * 300) { game_step(G, 1.0f / 60, (PlayerCmd){ {0,0}, false }); steps++;
            if (!G->bikes[0].alive || !G->bikes[1].alive) if (G->state == ST_PLAY) break; }
        for (int i = 0; i < 2; i++) if (!G->bikes[i].alive) causes[G->bikes[i].level][G->bikes[i].cause]++;
        int a0 = G->bikes[0].alive, a1 = G->bikes[1].alive;
        if (a0 == a1) (*draws)++; else if ((a0 && !swap) || (a1 && swap)) w++;
    }
    return w;
}
static void ffa(float* surv, int* wins) {                              /* 1E 1M 2H shuffled: survival per level + wins per level */
    int lv[4] = { 0, 1, 2, 2 }; Rng sh; rng_seed(&sh, 99); int cnt[3] = { 0 };
    for (int i = 0; i < 3; i++) { surv[i] = 0; wins[i] = 0; }
    bool hum[4] = { false };
    for (int r = 0; r < 120; r++) {
        int sp[4]; for (int i = 0; i < 4; i++) sp[i] = (r % 2) ? i * 2 + 1 : i * 2;
        for (int i = 3; i > 0; i--) { int j = (int)(rng_next(&sh) % (uint32_t)(i + 1)); int t = lv[i]; lv[i] = lv[j]; lv[j] = t; }
        G->rng.s ^= (uint32_t)(r * 104729 + 17);
        game_new_round_custom(G, 4, sp, hum); for (int i = 0; i < 4; i++) G->bikes[i].level = lv[i];
        int steps = 0; while (G->state != ST_OVER && steps < 60 * 300) { game_step(G, 1.0f / 60, (PlayerCmd){ {0,0}, false }); steps++;
            int al = 0; for (int i = 0; i < 4; i++) al += G->bikes[i].alive; if (al <= 1 && G->state == ST_PLAY) break; }
        for (int i = 0; i < 4; i++) { surv[lv[i]] += G->bikes[i].alive_time; cnt[lv[i]]++; if (G->bikes[i].alive) wins[lv[i]]++; }
    }
    for (int i = 0; i < 3; i++) surv[i] /= (float)cnt[i];
}
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    Map m; map_default(&m); G = game_create(&m); snprintf(G->scores_path, 260, "/tmp/tune_scores.txt");
    int dHE; int hE = duel(2, 0, 100, &dHE);
    printf("HARD beats EASY %d/100 (draw %d)\n", hE, dHE);
    const char* cn[5] = { "none", "wall", "others' trail", "own trail", "zone" };
    for (int l = 2; l >= 0; l -= 2) { printf("  deaths of %s: ", l == 2 ? "HARD" : "EASY"); for (int c = 1; c < 5; c++) printf("%s %d   ", cn[c], causes[l][c]); printf("\n"); }
    return 0;
}

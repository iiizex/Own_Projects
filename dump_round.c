/* tools/dump_round.c: kay-lb3 round dyal bots w kay-tbe3 l-mssarat (bach nchoufo l-AI b 3ini). */
#include "../src/game.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char** argv) {
    int seed = argc > 1 ? atoi(argv[1]) : 1;
    Map m; map_default(&m); Game* g = game_create(&m); g->rng.s ^= (uint32_t)seed * 2654435761u;
    snprintf(g->scores_path, 260, "/tmp/dump_scores.txt");
    int idx[4] = { 0, 2, 4, 6 }; bool hum[4] = { false };
    game_new_round_custom(g, 4, idx, hum);
    int lv[4] = { 2, 2, 1, 0 }; for (int i = 0; i < 4; i++) g->bikes[i].level = lv[i];
    PlayerCmd no = { { 0, 0 }, false };
    for (int s = 0; s < 60 * 120 && g->state != ST_OVER; s++) {
        game_step(g, 1.0f / 60, no);
        if (s % 3 == 0) for (int i = 0; i < 4; i++) if (g->bikes[i].alive || g->bikes[i].death_time + 0.05f > g->now) printf("P %d %.0f %.0f %d\n", i, g->bikes[i].pos.x, g->bikes[i].pos.y, g->bikes[i].boosting);
        GameEvent e; while (game_pop_event(g, &e)) if (e.type == GE_DEATH) printf("D %d %.0f %.0f %d %d\n", e.who, e.pos.x, e.pos.y, e.cause, e.other);
    }
    return 0;
}

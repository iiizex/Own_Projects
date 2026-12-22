#include "../src/game.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char** argv) {
    int la = atoi(argv[1]), lb = atoi(argv[2]), r0 = atoi(argv[3]);
    Map m; map_default(&m); Game* g = game_create(&m); snprintf(g->scores_path, 260, "/tmp/dd.txt");
    int idx[2] = { 0, 4 }; bool hum[2] = { false };
    g->rng.s ^= (uint32_t)(r0 * 7919 + 13);
    game_new_round_custom(g, 2, idx, hum); g->bikes[0].level = la; g->bikes[1].level = lb;
    for (int s = 0; s < 60 * 120 && g->state != ST_OVER; s++) {
        game_step(g, 1.0f / 60, (PlayerCmd){ {0,0}, false });
        if (s % 3 == 0) for (int i = 0; i < 2; i++) if (g->bikes[i].alive) printf("P %d %.0f %.0f %d\n", i, g->bikes[i].pos.x, g->bikes[i].pos.y, g->bikes[i].boosting);
        GameEvent e; while (game_pop_event(g, &e)) if (e.type == GE_DEATH) printf("D %d %.0f %.0f %d %d\n", e.who, e.pos.x, e.pos.y, e.cause, e.other);
        if (!g->bikes[0].alive || !g->bikes[1].alive) if (g->state == ST_PLAY) break;
    }
    return 0;
}

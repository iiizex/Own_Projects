#ifndef BOT_H
#define BOT_H
/* Bot AI. 3 levels (0 easy, 1 medium, 2 hard). */
#include "game.h"

void  bot_think(Game* g, int me);          /* sets b->target_angle and b->want_boost */
float bot_think_interval(int level);       /* seconds between decisions */
float bot_turn_rate(int level);            /* ch7al t9der tdour */
#endif

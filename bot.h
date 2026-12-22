#ifndef BOT_H
#define BOT_H
/* L-AI dyal l-bots. 3 mostawayat (0 easy, 1 medium, 2 hard). */
#include "game.h"

void  bot_think(Game* g, int me);          /* kay-7ot b->target_angle w b->want_boost */
float bot_think_interval(int level);       /* kol ch7al tanya kay-fekker */
float bot_turn_rate(int level);            /* ch7al t9der tdour */
#endif

#ifndef GRID_H
#define GRID_H
/* L-grid hiya "dakira" dyal l-3alam: kol case (FINE x FINE pixel) kat-3ref wach fiha 7ayt wla trail dyal chi moto.
 * Hakda l-collision w l-bots kay-3rfo f lehza wach kayn chi 7aja, bla ma-ykhdmo b l-ma2at dyal l-khtoot.
 * Kayn grid tani kbir (AI_CELL) khass b l-bots bach ychoufo l-"masa7a l-7ora". */
#include "config.h"
#include "util.h"
#include "map.h"

#define OWNER_EMPTY 0
#define OWNER_WALL  250
/* natija dyal grid_blocked: 0 = hor, 1..8 = trail dyal moto (n-1), w had l-qiyam: */
#define HIT_NONE    0
#define HIT_WALL    100
#define HIT_BORDER  101
#define HIT_ZONE    102

typedef struct {
    int   fw, fh, aw, ah;                 /* l-ab3ad b l-cases */
    float world_w, world_h;
    float now;                            /* wa9t l-round (tanya) */
    Rect  zone;                           /* l-mantiqa l-amina */
    unsigned char owner[FINE_MAX_H][FINE_MAX_W];
    float         stamp[FINE_MAX_H][FINE_MAX_W];   /* wa9t li t-ktbat fih l-case */
    unsigned char ai_wall[AI_MAX_H][AI_MAX_W];
    float         ai_until[AI_MAX_H][AI_MAX_W];    /* l-case kbira mhsoura 7ta had l-wa9t */
} Grid;

void grid_reset(Grid* g, const Map* m);
void grid_stamp(Grid* g, Vec2 a, Vec2 b, int id);          /* 7ot trail mn a l-b */
void grid_unstamp(Grid* g, Vec2 p, int id);                /* mse7 trail dyal id 7wala p */
int  grid_blocked(const Grid* g, Vec2 p, int me, int r);   /* r = ch7al cases 7wala n-n9ta (1 = 3x3) */
bool grid_ai_blocked(const Grid* g, int cx, int cy);
#endif

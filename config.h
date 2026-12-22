#ifndef CONFIG_H
#define CONFIG_H
/* ======================================================================
 *  config.h  -  kol l-arqam dyal l-l3ba f blasa wa7da.
 *  Bddel hna w 3awd compili: la t7tej t-mess f l-code.
 * ====================================================================== */

/* ---- l-map ---- */
#define TILE             90        /* 7ajm tile wa7da f l-map (pixel)                */
#define MAP_MAX_COLS     64
#define MAP_MAX_ROWS     48
#define MAX_WALL_RECTS   1024
#define MAX_SPAWNS       16
#define MAX_PADS         32

/* ---- grids (collision + AI) ---- */
#define FINE             6         /* pixel l-case f grid dyal collision             */
#define FINE_MAX_W       ((MAP_MAX_COLS * TILE) / FINE)
#define FINE_MAX_H       ((MAP_MAX_ROWS * TILE) / FINE)
#define AI_CELL          45        /* pixel l-case f grid dyal l-bots (kbira)        */
#define AI_MAX_W         ((MAP_MAX_COLS * TILE) / AI_CELL)
#define AI_MAX_H         ((MAP_MAX_ROWS * TILE) / AI_CELL)

/* ---- l-motos ---- */
#define MAX_BIKES        8
#define BOT_COUNT        3         /* 3dd l-bots (max 7)                             */
#define BIKE_SPEED       270.0f    /* sor3a 3adiya (pixel/tanya)                     */
#define BOOST_MULT       1.60f     /* sor3a f l-boost                                */
#define PAD_MULT         1.35f     /* sor3a bonus mn l-pad                           */
#define SPEED_ACCEL      900.0f    /* ch7al tsra3 / tbta2                            */
#define PLAYER_TURN      4.2f      /* ch7al t9der tdour (radian/tanya)               */
#define SELF_GRACE       0.30f     /* l-trail dyali l-jdid ma-ytouchinich            */
#define SPAWN_FREEZE     2.0f      /* countdown 9bel l-round                         */

/* ---- l-trail ---- */
#define TRAIL_LIFETIME   22.0f     /* ch7al tanya kat-b9a l-trail (0 = dima)         */
#define TRAIL_STEP       4.0f      /* kol ch7al pixel nzid nq6a                      */
#define MAX_TRAIL        4096
#define DEREZ_ON_DEATH   1         /* mni t-mout, trail dyalek kat-tkhtafa           */
#define DEREZ_DELAY      1.0f

/* ---- boost ---- */
#define ENERGY_MAX       100.0f
#define BOOST_DRAIN      38.0f     /* energy li kat-t7ref f tanya                    */
#define BOOST_REGEN      14.0f
#define BOOST_REGEN_WAIT 0.7f
#define BOOST_MIN_START  18.0f     /* khass 3ndek hadchi bach tbda boost             */
#define PAD_RADIUS       55.0f
#define PAD_COOLDOWN     6.0f
#define PAD_BOOST_TIME   1.8f
#define PAD_ENERGY       30.0f

/* ---- zone (kat-dyeq 7ta ykml l-round) ---- */
#define ZONE_START       45.0f     /* mn ch7al tanya tbda t-dyeq                     */
#define ZONE_END         140.0f    /* mn ch7al tanya tweslt l-7ajm l-s8ir            */
#define ZONE_MIN_HALF_W  420.0f    /* nsf 3ard l-zone f l-lekher                     */
#define ZONE_MIN_HALF_H  320.0f
#define ROUND_MAX_TIME   240.0f    /* ba3d hada = DRAW                               */
#define END_DELAY        1.3f      /* tanya dyal l-ntidha 9bel ma-yban "WIN/LOSE"    */

#endif

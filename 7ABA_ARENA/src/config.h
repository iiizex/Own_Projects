#ifndef CONFIG_H
#define CONFIG_H
/* ======================================================================
 *  config.h  -  all the game's numbers in one place.
 *  Change them here and recompile: no need to touch the code.
 * ====================================================================== */

/* ---- map ---- */
#define TILE             90        /* size of one map tile (pixels)                  */
#define MAP_MAX_COLS     64
#define MAP_MAX_ROWS     48
#define MAX_WALL_RECTS   1024
#define MAX_SPAWNS       16
#define MAX_PADS         32

/* ---- grids (collision + AI) ---- */
#define FINE             6         /* cell size in the collision grid (px)            */
#define FINE_MAX_W       ((MAP_MAX_COLS * TILE) / FINE)
#define FINE_MAX_H       ((MAP_MAX_ROWS * TILE) / FINE)
#define AI_CELL          45        /* cell size in the bot grid (coarse, px)        */
#define AI_MAX_W         ((MAP_MAX_COLS * TILE) / AI_CELL)
#define AI_MAX_H         ((MAP_MAX_ROWS * TILE) / AI_CELL)

/* ---- bikes ---- */
#define MAX_BIKES        8
#define BOT_COUNT        3         /* number of bots (max 7)                           */
#define BIKE_SPEED       270.0f    /* normal speed (pixels/sec)                     */
#define BOOST_MULT       1.60f     /* speed while boosting                              */
#define PAD_MULT         1.35f     /* bonus speed from a pad                           */
#define SPEED_ACCEL      900.0f    /* acceleration / deceleration rate                          */
#define PLAYER_TURN      4.2f      /* max turn rate (radians/sec)               */
#define SELF_GRACE       0.30f     /* own fresh trail doesn't kill you            */
#define SPAWN_FREEZE     2.0f      /* countdown before the round                         */

/* ---- trail ---- */
#define TRAIL_LIFETIME   22.0f     /* seconds a trail lasts (0 = forever)         */
#define TRAIL_STEP       4.0f      /* add a trail point every this many pixels                      */
#define MAX_TRAIL        4096
#define DEREZ_ON_DEATH   1         /* when you die, your trail disappears           */
#define DEREZ_DELAY      1.0f

/* ---- boost ---- */
#define ENERGY_MAX       100.0f
#define BOOST_DRAIN      38.0f     /* energy drained per second                    */
#define BOOST_REGEN      14.0f
#define BOOST_REGEN_WAIT 0.7f
#define BOOST_MIN_START  18.0f     /* energy needed to start boosting             */
#define PAD_RADIUS       55.0f
#define PAD_COOLDOWN     6.0f
#define PAD_BOOST_TIME   1.8f
#define PAD_ENERGY       30.0f

/* ---- zone (shrinks until the round ends) ---- */
#define ZONE_START       45.0f     /* seconds after which it starts shrinking                     */
#define ZONE_END         140.0f    /* seconds after which it reaches minimum size            */
#define ZONE_MIN_HALF_W  420.0f    /* half-width of the zone at the end                     */
#define ZONE_MIN_HALF_H  320.0f
#define ROUND_MAX_TIME   240.0f    /* after this = DRAW                               */
#define END_DELAY        1.3f      /* seconds of delay before "WIN/LOSE" shows    */

#endif

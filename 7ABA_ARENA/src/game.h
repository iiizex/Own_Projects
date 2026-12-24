#ifndef GAME_H
#define GAME_H
/* Game logic: rounds, collisions, kills, zone, pads, results. No raylib dependency. */
#include "config.h"
#include "util.h"
#include "map.h"
#include "grid.h"
#include "bike.h"
#include "skins.h"

typedef enum { ST_COUNTDOWN, ST_PLAY, ST_OVER } GameState;
typedef enum { RES_NONE, RES_WIN, RES_LOSE, RES_DRAW } Result;
typedef enum { GE_NONE, GE_GO, GE_DEATH, GE_PAD, GE_BOOST, GE_DEREZ, GE_OVER, GE_COIN } GameEventType;

typedef struct { int type, who, other, cause; Vec2 pos; } GameEvent;     /* read by the renderer and audio */
typedef struct { int wins[3], losses, draws, kills, rounds; float best_time; } Stats;
typedef struct { Vec2 aim; bool boost; float steer; bool use_steer; } PlayerCmd;   /* use_steer: chase cam / keyboard: steer -1..1 (analog), aim is unused */

/* ---- match = 5 rounds, can't quit until it ends; coins spread across the map, max 30 per match ---- */
#define MATCH_ROUNDS     5
#define MATCH_COIN_CAP   30
#define COINS_PER_ROUND  10
#define MAX_COINS        16
#define COIN_RADIUS      48.0f
typedef struct { Vec2 pos; bool active; } Coin;
typedef struct { int round, won, lost, drawn, coins, kills; bool active, over; } Match;                      /* aim = mouse position in the world */

typedef struct Game {
    Map map; Grid grid;
    Bike bikes[MAX_BIKES]; int n_bikes;
    float pad_cd[MAX_PADS];
    Coin  coins[MAX_COINS]; Match match; int player_skin;
    GameState state; Result result;
    float timer, now; bool ending; float end_timer;
    Rect zone; bool zone_active;
    int level; int bot_count;
    Stats stats; char scores_path[260];
    GameEvent ev[64]; int ev_head, ev_n;
    Rng rng;
} Game;

Game*   game_create(const Map* m);
void    game_destroy(Game* g);
void    game_new_round(Game* g);                               /* regular round: 1 player + bot_count bots */
void    game_set_map(Game* g, const Map* m);                   /* change the map (before game_start_match) */
void    game_start_match(Game* g);                             /* new match: round 1/5 */
void    game_next_round(Game* g);                              /* next round in the match (if any) */
void    game_new_round_custom(Game* g, int n, const int* spawn_idx, const bool* is_human);
void    game_set_level(Game* g, int level);
void    game_step(Game* g, float dt, PlayerCmd pc);
bool    game_pop_event(Game* g, GameEvent* out);
Rect    game_zone_at(const Game* g, float t);
void    stats_load(Game* g);
void    stats_save(const Game* g);
#endif

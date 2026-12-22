#ifndef GAME_H
#define GAME_H
/* Logic dyal l-l3ba: round, collision, kills, zone, pads, ntaij. Ma-fih 7ta raylib. */
#include "config.h"
#include "util.h"
#include "map.h"
#include "grid.h"
#include "bike.h"
#include "skins.h"

typedef enum { ST_COUNTDOWN, ST_PLAY, ST_OVER } GameState;
typedef enum { RES_NONE, RES_WIN, RES_LOSE, RES_DRAW } Result;
typedef enum { GE_NONE, GE_GO, GE_DEATH, GE_PAD, GE_BOOST, GE_DEREZ, GE_OVER, GE_COIN } GameEventType;

typedef struct { int type, who, other, cause; Vec2 pos; } GameEvent;     /* kay-9ra-hom l-render w s-saout */
typedef struct { int wins[3], losses, draws, kills, rounds; float best_time; } Stats;
typedef struct { Vec2 aim; bool boost; float steer; bool use_steer; } PlayerCmd;   /* use_steer: chase cam / clavier: steer -1..1 (analog), aim ma-kay-t-st3mlch */

/* ---- match = 5 rounds, ma-t9drch tkhrj 7ta ykml; coins mfrqin f l-map, max 30 l-match ---- */
#define MATCH_ROUNDS     5
#define MATCH_COIN_CAP   30
#define COINS_PER_ROUND  10
#define MAX_COINS        16
#define COIN_RADIUS      48.0f
typedef struct { Vec2 pos; bool active; } Coin;
typedef struct { int round, won, lost, drawn, coins, kills; bool active, over; } Match;                      /* aim = fin l-mouse f l-3alam */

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
void    game_new_round(Game* g);                               /* round 3adi: 1 la3ib + bot_count */
void    game_set_map(Game* g, const Map* m);                   /* bddl l-map (9bl game_start_match) */
void    game_start_match(Game* g);                             /* match jdid: round 1/5 */
void    game_next_round(Game* g);                              /* round jay f l-match (ila mazal) */
void    game_new_round_custom(Game* g, int n, const int* spawn_idx, const bool* is_human);
void    game_set_level(Game* g, int level);
void    game_step(Game* g, float dt, PlayerCmd pc);
bool    game_pop_event(Game* g, GameEvent* out);
Rect    game_zone_at(const Game* g, float t);
void    stats_load(Game* g);
void    stats_save(const Game* g);
#endif

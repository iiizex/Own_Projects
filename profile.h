#ifndef PROFILE_H
#define PROFILE_H
/* L-profile dyal l-la3ib: smiya, ID, tswira, coins, styles li chrit, settings. Kat-t-sjjl f profile.sav (text).
 * Bla raylib => mtteste. L-ID howa li ghadi y-khdm f l-online/friends mn b3d. */
#include <stdint.h>
#include <stdbool.h>
#include "skins.h"

#define PROFILE_NAME_LEN 20
#define PROFILE_ID_LEN   12                /* "7A-K3F9Q2XM" */
enum { THEME_RETRO = 0, THEME_PS2 = 1 };
enum { CAM_TILT = 0, CAM_CHASE = 1 };

typedef struct {
    char name[PROFILE_NAME_LEN + 1];
    char id[PROFILE_ID_LEN + 1];
    int  avatar;                           /* 0..7 = lon + l-7arf l-lawl, 100 = tswira dyalk (avatar.png) */
    int  coins;                            /* l-flous l-7aliya */
    uint32_t owned;                        /* bitmask d-styles li chrit */
    int  skin;                             /* l-style li lbsti */
    int  matches_played, matches_won, lifetime_coins;
    /* stats dyal l-ROUNDS (kat-t-zad kol round, machi ghir kol match) */
    int  rounds_played, rounds_won, rounds_lost, rounds_drawn;
    int  kills, cur_streak, best_streak;   /* streak = rounds mtwaliya li rb7ti */
    float best_survive;                    /* ahsan mouda survie f round (tanya) */
    float master, music, sfx;              /* 0..1 */
    int  theme, cam_mode; float shake;     /* shake: 0..1.5 */
    bool fullscreen;
} Profile;

void profile_defaults(Profile* p, uint32_t seed);
void profile_make_id(char out[PROFILE_ID_LEN + 1], uint32_t seed);
bool profile_load(Profile* p, const char* path);          /* false ila ma-kaynch l-fichier (kay-7ot defaults) */
bool profile_save(const Profile* p, const char* path);
bool profile_owns(const Profile* p, int skin);
bool profile_can_buy(const Profile* p, int skin);
bool profile_buy(Profile* p, int skin);                   /* kay-khsm l-flous w kay-7ot l-style f l-chrawat */
bool profile_equip(Profile* p, int skin);                 /* ghir ila chritih */
void profile_set_name(Profile* p, const char* name);      /* kay-nqqi (7rouf/arqam/fra8 w _ - ) */
void profile_bank_match(Profile* p, int coins, bool won); /* ba3d l-match */
enum { ROUND_LOSE = -1, ROUND_DRAW = 0, ROUND_WIN = 1 };
void profile_bank_round(Profile* p, int result, int kills, float survive); /* ba3d kol round */
int  profile_round_winrate(const Profile* p);             /* 0..100 (% dyal rounds rbo7a) */
int  profile_match_winrate(const Profile* p);
#endif

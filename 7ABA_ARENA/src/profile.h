#ifndef PROFILE_H
#define PROFILE_H
/* Player profile: name, ID, avatar, coins, owned skins, settings. Saved to profile.sav (text).
 * No raylib, so it's testable. The ID will be used for online/friends later. */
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
    int  avatar;                           /* 0..7 = color + first letter, 100 = custom picture (avatar.png) */
    int  coins;                            /* current coins */
    uint32_t owned;                        /* bitmask of owned skins */
    int  skin;                             /* equipped skin */
    int  matches_played, matches_won, lifetime_coins;
    /* ROUND stats (updated every round, not just every match) */
    int  rounds_played, rounds_won, rounds_lost, rounds_drawn;
    int  kills, cur_streak, best_streak;   /* streak = consecutive rounds won */
    float best_survive;                    /* best survival time in a round (seconds) */
    float master, music, sfx;              /* 0..1 */
    int  theme, cam_mode; float shake;     /* shake: 0..1.5 */
    bool fullscreen;
} Profile;

void profile_defaults(Profile* p, uint32_t seed);
void profile_make_id(char out[PROFILE_ID_LEN + 1], uint32_t seed);
bool profile_load(Profile* p, const char* path);          /* false if the file doesn't exist (sets defaults) */
bool profile_save(const Profile* p, const char* path);
bool profile_owns(const Profile* p, int skin);
bool profile_can_buy(const Profile* p, int skin);
bool profile_buy(Profile* p, int skin);                   /* deducts coins and adds the skin to owned */
bool profile_equip(Profile* p, int skin);                 /* only if owned */
void profile_set_name(Profile* p, const char* name);      /* sanitizes (letters/digits/space and _ - ) */
void profile_bank_match(Profile* p, int coins, bool won); /* after a match */
enum { ROUND_LOSE = -1, ROUND_DRAW = 0, ROUND_WIN = 1 };
void profile_bank_round(Profile* p, int result, int kills, float survive); /* after each round */
int  profile_round_winrate(const Profile* p);             /* 0..100 (% of rounds won) */
int  profile_match_winrate(const Profile* p);
#endif

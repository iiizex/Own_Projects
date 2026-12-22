#include "profile.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void profile_make_id(char out[PROFILE_ID_LEN + 1], uint32_t seed) {
    static const char alpha[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";       /* bla 0/O/1/I/L: ma-ytkhlt-ch */
    Rng r; rng_seed(&r, seed ? seed : 1); for (int i = 0; i < 5; i++) rng_next(&r);
    out[0] = '7'; out[1] = 'A'; out[2] = '-';
    for (int i = 3; i < PROFILE_ID_LEN; i++) out[i] = alpha[rng_next(&r) % 31u];
    out[PROFILE_ID_LEN] = 0;
}

void profile_defaults(Profile* p, uint32_t seed) {
    memset(p, 0, sizeof *p);
    snprintf(p->name, sizeof p->name, "Player");
    profile_make_id(p->id, seed);
    p->avatar = (int)(seed % 8u);
    p->owned = 1u | 2u;                                                   /* l-2 styles l-majaniyin */
    p->skin = 0;
    p->master = 0.8f; p->music = 0.6f; p->sfx = 0.8f;
    p->theme = THEME_RETRO; p->cam_mode = CAM_TILT; p->shake = 1.0f; p->fullscreen = false;
}

static float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

bool profile_save(const Profile* p, const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) return false;
    fprintf(f, "name=%s\nid=%s\navatar=%d\ncoins=%d\nowned=%u\nskin=%s\n", p->name, p->id, p->avatar, p->coins, (unsigned)p->owned, skin_get(p->skin)->id);
    fprintf(f, "matches_played=%d\nmatches_won=%d\nlifetime_coins=%d\n", p->matches_played, p->matches_won, p->lifetime_coins);
    fprintf(f, "rounds_played=%d\nrounds_won=%d\nrounds_lost=%d\nrounds_drawn=%d\nkills=%d\ncur_streak=%d\nbest_streak=%d\nbest_survive=%.2f\n",
            p->rounds_played, p->rounds_won, p->rounds_lost, p->rounds_drawn, p->kills, p->cur_streak, p->best_streak, p->best_survive);
    fprintf(f, "master=%.2f\nmusic=%.2f\nsfx=%.2f\ntheme=%d\ncam_mode=%d\nshake=%.2f\nfullscreen=%d\n", p->master, p->music, p->sfx, p->theme, p->cam_mode, p->shake, p->fullscreen ? 1 : 0);
    return fclose(f) == 0;
}

bool profile_load(Profile* p, const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return false;
    char line[160];
    while (fgets(line, sizeof line, f)) {
        char* eq = strchr(line, '='); if (!eq) continue;
        *eq = 0; char* k = line; char* v = eq + 1;
        size_t l = strlen(v); while (l > 0 && (v[l - 1] == '\n' || v[l - 1] == '\r')) v[--l] = 0;
        if (!strcmp(k, "name")) profile_set_name(p, v);
        else if (!strcmp(k, "id") && strlen(v) == PROFILE_ID_LEN) snprintf(p->id, sizeof p->id, "%s", v);
        else if (!strcmp(k, "avatar")) p->avatar = atoi(v);
        else if (!strcmp(k, "coins")) p->coins = atoi(v) < 0 ? 0 : atoi(v);
        else if (!strcmp(k, "owned")) p->owned = (uint32_t)strtoul(v, NULL, 10) | 1u;
        else if (!strcmp(k, "skin")) { int s = skin_find(v); if (s >= 0) p->skin = s; }
        else if (!strcmp(k, "matches_played")) p->matches_played = atoi(v);
        else if (!strcmp(k, "matches_won")) p->matches_won = atoi(v);
        else if (!strcmp(k, "lifetime_coins")) p->lifetime_coins = atoi(v);
        else if (!strcmp(k, "rounds_played")) p->rounds_played = atoi(v) < 0 ? 0 : atoi(v);
        else if (!strcmp(k, "rounds_won")) p->rounds_won = atoi(v) < 0 ? 0 : atoi(v);
        else if (!strcmp(k, "rounds_lost")) p->rounds_lost = atoi(v) < 0 ? 0 : atoi(v);
        else if (!strcmp(k, "rounds_drawn")) p->rounds_drawn = atoi(v) < 0 ? 0 : atoi(v);
        else if (!strcmp(k, "kills")) p->kills = atoi(v) < 0 ? 0 : atoi(v);
        else if (!strcmp(k, "cur_streak")) p->cur_streak = atoi(v) < 0 ? 0 : atoi(v);
        else if (!strcmp(k, "best_streak")) p->best_streak = atoi(v) < 0 ? 0 : atoi(v);
        else if (!strcmp(k, "best_survive")) { float s = (float)atof(v); p->best_survive = s < 0 ? 0 : s; }
        else if (!strcmp(k, "master")) p->master = clamp01((float)atof(v));
        else if (!strcmp(k, "music")) p->music = clamp01((float)atof(v));
        else if (!strcmp(k, "sfx")) p->sfx = clamp01((float)atof(v));
        else if (!strcmp(k, "theme")) p->theme = atoi(v) == THEME_PS2 ? THEME_PS2 : THEME_RETRO;
        else if (!strcmp(k, "cam_mode")) p->cam_mode = atoi(v) == CAM_CHASE ? CAM_CHASE : CAM_TILT;
        else if (!strcmp(k, "shake")) { float s = (float)atof(v); p->shake = s < 0 ? 0 : (s > 1.5f ? 1.5f : s); }
        else if (!strcmp(k, "fullscreen")) p->fullscreen = atoi(v) != 0;
    }
    fclose(f);
    if (!profile_owns(p, p->skin)) p->skin = 0;
    return true;
}

bool profile_owns(const Profile* p, int skin) { return skin >= 0 && skin < skin_count() && (p->owned >> skin & 1u); }
bool profile_can_buy(const Profile* p, int skin) { return skin >= 0 && skin < skin_count() && !profile_owns(p, skin) && p->coins >= skin_get(skin)->price; }
bool profile_buy(Profile* p, int skin) {
    if (!profile_can_buy(p, skin)) return false;
    p->coins -= skin_get(skin)->price; p->owned |= 1u << skin; return true;
}
bool profile_equip(Profile* p, int skin) { if (!profile_owns(p, skin)) return false; p->skin = skin; return true; }

void profile_set_name(Profile* p, const char* name) {
    int k = 0;
    for (int i = 0; name[i] && k < PROFILE_NAME_LEN; i++) {
        unsigned char c = (unsigned char)name[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == ' ' || c == '.';
        if (ok && !(c == ' ' && k == 0)) p->name[k++] = (char)c;
    }
    while (k > 0 && p->name[k - 1] == ' ') k--;
    p->name[k] = 0;
    if (k == 0) snprintf(p->name, sizeof p->name, "Player");
}

void profile_bank_match(Profile* p, int coins, bool won) {
    if (coins < 0) coins = 0;
    p->coins += coins; p->lifetime_coins += coins; p->matches_played++; if (won) p->matches_won++;
}

void profile_bank_round(Profile* p, int result, int kills, float survive) {
    p->rounds_played++;
    if (result == ROUND_WIN)       { p->rounds_won++; p->cur_streak++; if (p->cur_streak > p->best_streak) p->best_streak = p->cur_streak; }
    else if (result == ROUND_LOSE) { p->rounds_lost++; p->cur_streak = 0; }
    else                           { p->rounds_drawn++; p->cur_streak = 0; }
    if (kills > 0) p->kills += kills;
    if (survive > p->best_survive) p->best_survive = survive;
}
int profile_round_winrate(const Profile* p) { return p->rounds_played > 0 ? (int)(100.0f * (float)p->rounds_won / (float)p->rounds_played + 0.5f) : 0; }
int profile_match_winrate(const Profile* p) { return p->matches_played > 0 ? (int)(100.0f * (float)p->matches_won / (float)p->matches_played + 0.5f) : 0; }

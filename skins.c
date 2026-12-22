#include "skins.h"
#include <string.h>

/*  id           name              group        price  body            accent           glow             trail         trail2           accessory       fx        */
static const Skin SKINS[] = {
 { "neon_cyan",  "Neon Cyan",      "BASIC",         0, {  0,230,255}, {255,255,255}, {  0,230,255}, TR_SOLID,    {  0,  0,  0}, ACC_NONE,      FX_NONE   },
 { "hot_magenta","Hot Magenta",    "BASIC",         0, {255, 40,200}, {255,255,255}, {255, 40,200}, TR_SOLID,    {  0,  0,  0}, ACC_NONE,      FX_NONE   },
 { "solar",      "Solar Yellow",   "BASIC",        80, {255,225,  0}, { 40, 40, 40}, {255,225,  0}, TR_SOLID,    {  0,  0,  0}, ACC_NONE,      FX_NONE   },
 { "toxic",      "Toxic Green",    "BASIC",        80, { 90,255,100}, { 20, 60, 20}, { 90,255,100}, TR_GRADIENT, { 20,120, 30}, ACC_NONE,      FX_NONE   },
 { "crimson",    "Crimson",        "BASIC",       120, {255, 60, 70}, {255,200,200}, {255, 60, 70}, TR_SOLID,    {  0,  0,  0}, ACC_NONE,      FX_NONE   },
 { "violet",     "Violet",         "BASIC",       120, {160,130,255}, {255,255,255}, {160,130,255}, TR_GRADIENT, { 80, 40,200}, ACC_NONE,      FX_NONE   },
 { "santa",      "Santa",          "CHRISTMAS",   300, {220, 30, 40}, {255,255,255}, {255, 70, 70}, TR_STRIPES,  {255,255,255}, ACC_SANTA_HAT, FX_SNOW   },
 { "reindeer",   "Reindeer",       "CHRISTMAS",   280, {150,100, 50}, {230, 30, 30}, {255,170, 90}, TR_STRIPES,  {230, 30, 30}, ACC_ANTLERS,   FX_SNOW   },
 { "frost",      "Frost",          "CHRISTMAS",   320, {190,235,255}, {255,255,255}, {120,210,255}, TR_GRADIENT, {255,255,255}, ACC_HALO,      FX_SNOW   },
 { "pumpkin",    "Jack-o-Lantern", "HALLOWEEN",   300, {255,120,  0}, { 40,  0, 60}, {255,140,  0}, TR_STRIPES,  {120, 40,200}, ACC_PUMPKIN,   FX_EMBERS },
 { "phantom",    "Phantom",        "HALLOWEEN",   360, {230,235,255}, {120, 80,255}, {150,110,255}, TR_GRADIENT, {255,255,255}, ACC_NONE,      FX_STARS  },
 { "vampire",    "Vampire",        "HALLOWEEN",   340, {120,  0, 30}, { 20, 20, 30}, {255, 30, 60}, TR_SOLID,    {  0,  0,  0}, ACC_BAT_WINGS, FX_EMBERS },
 { "chrome",     "Chrome",         "PREMIUM",     450, {200,210,230}, { 40, 60,120}, {180,200,255}, TR_SOLID,    {  0,  0,  0}, ACC_NONE,      FX_NONE   },
 { "inferno",    "Inferno",        "PREMIUM",     500, {255, 80,  0}, {255,220, 60}, {255,120,  0}, TR_GRADIENT, {255,230, 50}, ACC_HORNS,     FX_EMBERS },
 { "galaxy",     "Galaxy",         "PREMIUM",     520, { 90, 60,200}, {255,255,255}, {140,100,255}, TR_GRADIENT, { 30,220,255}, ACC_NONE,      FX_STARS  },
 { "royal_gold", "Royal Gold",     "PREMIUM",     700, {255,200, 40}, {255,255,200}, {255,210, 60}, TR_SOLID,    {  0,  0,  0}, ACC_CROWN,     FX_STARS  },
 { "rainbow",    "Rainbow Rider",  "PREMIUM",     800, {255,255,255}, {255,255,255}, {255,255,255}, TR_RAINBOW,  {  0,  0,  0}, ACC_HALO,      FX_STARS  },
};
#define N_SKINS ((int)(sizeof SKINS / sizeof SKINS[0]))

int skin_count(void) { return N_SKINS; }
const Skin* skin_get(int i) { if (i < 0) i = 0; if (i >= N_SKINS) i = N_SKINS - 1; return &SKINS[i]; }
int skin_find(const char* id) { for (int i = 0; i < N_SKINS; i++) if (!strcmp(SKINS[i].id, id)) return i; return -1; }

#ifndef SKINS_H
#define SKINS_H
/* Bike skins (shop). Data-driven: add a skin = add a row to SKINS[] (skins.c). Max 32. */
#include <stdbool.h>

enum { TR_SOLID, TR_STRIPES, TR_GRADIENT, TR_RAINBOW };                 /* trail type */
enum { ACC_NONE, ACC_SANTA_HAT, ACC_ANTLERS, ACC_PUMPKIN, ACC_BAT_WINGS, ACC_HORNS, ACC_CROWN, ACC_HALO };
enum { FX_NONE, FX_SNOW, FX_EMBERS, FX_STARS };                         /* skin particles */

typedef struct {
    const char* id;                    /* never change (saved in the profile) */
    const char* name; const char* group;
    int price;
    unsigned char body[3], accent[3], glow[3];   /* body color, accent color, trail/glow color */
    unsigned char trail, trail2[3];              /* trail type and its second color */
    unsigned char accessory, fx;
} Skin;

#define SKIN_MAX 32
int         skin_count(void);
const Skin* skin_get(int i);                      /* any index returns a valid skin (clamped) */
int         skin_find(const char* id);            /* -1 if not found */
#endif

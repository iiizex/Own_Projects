#ifndef SKINS_H
#define SKINS_H
/* L-styles dyal l-motos (shop). Data-driven: zid style = zid satr f SKINS[] (skins.c). Max 32. */
#include <stdbool.h>

enum { TR_SOLID, TR_STRIPES, TR_GRADIENT, TR_RAINBOW };                 /* nw3 d-trail */
enum { ACC_NONE, ACC_SANTA_HAT, ACC_ANTLERS, ACC_PUMPKIN, ACC_BAT_WINGS, ACC_HORNS, ACC_CROWN, ACC_HALO };
enum { FX_NONE, FX_SNOW, FX_EMBERS, FX_STARS };                         /* particles dyal l-style */

typedef struct {
    const char* id;                    /* ma-t-bddlouch (kayt-sjjl f profile) */
    const char* name; const char* group;
    int price;
    unsigned char body[3], accent[3], glow[3];   /* lon l-jism, l-lon tani, lon l-trail/glow */
    unsigned char trail, trail2[3];              /* nw3 w l-lon tani dyal l-trail */
    unsigned char accessory, fx;
} Skin;

#define SKIN_MAX 32
int         skin_count(void);
const Skin* skin_get(int i);                      /* ay index kay-rj3 skin s7i7 (clamp) */
int         skin_find(const char* id);            /* -1 ila ma-kaynch */
#endif

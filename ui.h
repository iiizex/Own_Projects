#ifndef UI_H
#define UI_H
/* L-menus: MAIN / PLAY / SHOP / PROFILE / SETTINGS. Kay-rsmo foq showroom 3D (l-moto dyalk kat-dour). */
#include "raylib.h"
#include "profile.h"
#include "render.h"
#include "audio.h"
#include "online.h"

typedef enum { UI_MAIN, UI_PLAY, UI_SHOP, UI_PROFILE, UI_SETTINGS, UI_ONLINE, UI_CREDITS } UiScreen;
typedef enum { UIA_NONE, UIA_START_MATCH, UIA_QUIT } UiAction;

typedef struct {
    UiScreen screen; int difficulty; int tab, sel, scroll_row;
    bool name_edit; float t; char toast[160]; float toast_t;
    Texture2D avatar; bool has_avatar;
    float ox, oy, u, mx, my; bool click, down; int drag_id;
    Online online; int focus; bool login_mode;                              /* online: compte + friends + party */
    char f_email[96], f_user[PROFILE_NAME_LEN + 1], f_code[8], f_friend[16], f_server[128];
    int seen_note, scroll_friends; char confirm_id[PROFILE_ID_LEN + 1];
    int map_sel, n_maps; bool map_forced; char map_names[48][32], map_paths[48][160];   /* map_sel: 0 = RANDOM, 1..n_maps */
} Ui;

void     ui_init(Ui* ui, const Profile* p);
void     ui_shutdown(Ui* ui);
void     ui_set_server(Ui* ui, const char* host, int port);
UiAction ui_frame(Ui* ui, Render* R, Profile* p, Audio* a, float dt);   /* dakhl BeginDrawing: kay-rsm showroom + UI */
#endif

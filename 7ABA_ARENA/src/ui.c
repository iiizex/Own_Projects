#include "ui.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROFILE_PATH "profile.sav"
#define AVATAR_PATH  "avatar.png"
static const char* TABS[5] = { "ALL", "BASIC", "CHRISTMAS", "HALLOWEEN", "PREMIUM" };
static const char* LEVELS[3] = { "EASY", "MEDIUM", "HARD" };
static const Color AVATAR_COL[8] = { { 0, 200, 230, 255 }, { 230, 50, 190, 255 }, { 230, 200, 0, 255 }, { 80, 220, 90, 255 }, { 240, 130, 0, 255 }, { 140, 110, 240, 255 }, { 235, 70, 70, 255 }, { 200, 215, 240, 255 } };
#define UI_ACCENT ((Color){ 0, 220, 255, 255 })
#define UI_GOLD ((Color){ 255, 215, 60, 255 })

static void toast(Ui* ui, const char* t) { snprintf(ui->toast, sizeof ui->toast, "%s", t); ui->toast_t = 2.5f; }
static void save(const Profile* p) { profile_save(p, PROFILE_PATH); }

/* ---------------- widgets ---------------- */
static bool inside(const Ui* ui, Rectangle r) { return ui->mx >= r.x && ui->mx <= r.x + r.width && ui->my >= r.y && ui->my <= r.y + r.height; }
static void txt(const char* t, float x, float y, int size, Color c) { DrawText(t, (int)x + 2, (int)y + 2, size, (Color){ 0, 0, 0, 160 }); DrawText(t, (int)x, (int)y, size, c); }
static void txt_c(const char* t, float cx, float y, int size, Color c) { txt(t, cx - (float)MeasureText(t, size) * 0.5f, y, size, c); }

static bool button(Ui* ui, Audio* a, Rectangle r, const char* label, int size, Color accent, bool enabled, bool selected) {
    bool hover = enabled && inside(ui, r);
    Color fill = selected ? (Color){ accent.r / 3, accent.g / 3, accent.b / 3, 235 } : (hover ? (Color){ 30, 40, 70, 235 } : (Color){ 10, 14, 30, 215 });
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, hover || selected ? 3.0f : 2.0f, enabled ? accent : (Color){ 90, 90, 110, 255 });
    txt_c(label, r.x + r.width * 0.5f, r.y + (r.height - (float)size) * 0.5f, size, enabled ? WHITE : (Color){ 130, 130, 150, 255 });
    if (hover && ui->click) { audio_play(a, SFX_CLICK, 0.6f); return true; }
    return false;
}

static bool slider(Ui* ui, int id, Rectangle r, float* v) {
    bool changed = false;
    if (ui->click && inside(ui, (Rectangle){ r.x - 8, r.y - 10, r.width + 16, r.height + 20 })) ui->drag_id = id;
    if (!ui->down) { if (ui->drag_id == id) ui->drag_id = 0; }
    if (ui->drag_id == id) { float nv = clampf((ui->mx - r.x) / r.width, 0, 1); if (nv != *v) { *v = nv; changed = true; } }
    DrawRectangleRec(r, (Color){ 20, 26, 50, 255 }); DrawRectangle((int)r.x, (int)r.y, (int)(r.width * *v), (int)r.height, UI_ACCENT);
    DrawRectangleLinesEx(r, 2, (Color){ 200, 220, 255, 200 });
    DrawCircle((int)(r.x + r.width * *v), (int)(r.y + r.height * 0.5f), r.height * 0.9f, WHITE);
    return changed;
}

static void draw_avatar(const Ui* ui, const Profile* p, float cx, float cy, float r) {
    if (p->avatar == 100 && ui->has_avatar) {
        DrawTexturePro(ui->avatar, (Rectangle){ 0, 0, (float)ui->avatar.width, (float)ui->avatar.height }, (Rectangle){ cx - r, cy - r, r * 2, r * 2 }, (Vector2){ 0, 0 }, 0, WHITE);
        DrawRectangleLinesEx((Rectangle){ cx - r, cy - r, r * 2, r * 2 }, 4, UI_ACCENT); return;
    }
    Color c = AVATAR_COL[((p->avatar % 8) + 8) % 8];
    DrawCircle((int)cx, (int)cy, r, c); DrawCircle((int)cx, (int)cy, r * 0.82f, (Color){ c.r / 2, c.g / 2, c.b / 2, 255 });
    char ch[2] = { p->name[0] >= 'a' && p->name[0] <= 'z' ? (char)(p->name[0] - 32) : p->name[0], 0 };
    txt_c(ch, cx, cy - r * 0.45f, (int)(r * 1.0f), WHITE);
    DrawCircleLines((int)cx, (int)cy, r, WHITE);
}

static void load_avatar(Ui* ui, const Profile* p) {
    if (ui->has_avatar) { UnloadTexture(ui->avatar); ui->has_avatar = false; }
    if (p->avatar == 100 && file_exists(AVATAR_PATH)) { ui->avatar = LoadTexture(AVATAR_PATH); ui->has_avatar = ui->avatar.id != 0; }
}

void ui_init(Ui* ui, const Profile* p) { memset(ui, 0, sizeof *ui); ui->difficulty = 1; load_avatar(ui, p); online_init(&ui->online, NULL, 0); snprintf(ui->f_email, sizeof ui->f_email, "%s", ui->online.email); }
void ui_set_server(Ui* ui, const char* host, int port) { snprintf(ui->online.host, sizeof ui->online.host, "%s", host); ui->online.port = port; }
void ui_shutdown(Ui* ui) { if (ui->has_avatar) UnloadTexture(ui->avatar); }

static void coin_icon(float x, float y, float r) { DrawCircle((int)x, (int)y, r, (Color){ 255, 205, 40, 255 }); DrawCircle((int)x, (int)y, r * 0.62f, (Color){ 255, 236, 140, 255 }); }

/* ---------------- screens ---------------- */
static int inbox_count(const Online* o) { return o->n_req_in + o->n_inv; }

/* bar: green = rounds won, red = lost, gold = draws */
static void stats_bar(int x, int y, int w, int h, const Profile* p) {
    DrawRectangle(x, y, w, h, (Color){ 10, 14, 30, 230 });
    int tot = p->rounds_played;
    if (tot > 0) {
        int ww = w * p->rounds_won / tot, wl = w * p->rounds_lost / tot, wd = w - ww - wl;
        DrawRectangle(x, y, ww, h, (Color){ 90, 255, 130, 255 });
        DrawRectangle(x + ww, y, wl, h, (Color){ 255, 80, 90, 255 });
        DrawRectangle(x + ww + wl, y, wd, h, (Color){ 255, 220, 80, 255 });
    }
    DrawRectangleLines(x, y, w, h, UI_ACCENT);
}

static void stats_card(Ui* ui, const Profile* p) {
    (void)ui; Rectangle r = { 700, 170, 500, 300 };
    DrawRectangleRec(r, (Color){ 8, 12, 28, 200 }); DrawRectangleLinesEx(r, 2.0f, UI_ACCENT);
    char b[96];
    txt("YOUR STATS", 724, 186, 26, UI_ACCENT);
    snprintf(b, sizeof b, "%d%%", profile_round_winrate(p)); txt(b, 724, 226, 64, (Color){ 90, 255, 130, 255 }); txt("round win rate", 724, 296, 20, (Color){ 190, 215, 255, 255 });
    snprintf(b, sizeof b, "WON %d    LOST %d    DRAW %d", p->rounds_won, p->rounds_lost, p->rounds_drawn); txt(b, 724, 332, 22, WHITE);
    stats_bar(724, 366, 452, 14, p);
    snprintf(b, sizeof b, "rounds %d    matches won %d / %d", p->rounds_played, p->matches_won, p->matches_played); txt(b, 724, 394, 20, (Color){ 200, 225, 255, 255 });
    snprintf(b, sizeof b, "kills %d    best streak %d", p->kills, p->best_streak); txt(b, 724, 424, 20, (Color){ 200, 225, 255, 255 });
}

static UiAction screen_main(Ui* ui, Profile* p, Audio* a) {
    txt("7ABA ARENA", 60, 40, 72, UI_ACCENT); txt("neon light-bike arena", 64, 118, 22, (Color){ 190, 215, 255, 255 });
    static const char* L[7] = { "PLAY", "ONLINE", "SHOP", "PROFILE", "SETTINGS", "CREDITS", "QUIT" };
    for (int i = 0; i < 7; i++) {
        Rectangle r = { 60, 160 + 58 * (float)i, 320, 50 };
        if (button(ui, a, r, L[i], 26, i == 6 ? (Color){ 255, 90, 100, 255 } : (i == 1 ? (Color){ 90, 255, 130, 255 } : UI_ACCENT), true, false)) {
            if (i == 0) ui->screen = UI_PLAY;
            else if (i == 1) { ui->screen = UI_ONLINE; ui->focus = 0; online_connect(&ui->online); }
            else if (i == 2) { ui->screen = UI_SHOP; ui->sel = p->skin; ui->scroll_row = 0; }
            else if (i == 3) ui->screen = UI_PROFILE; else if (i == 4) ui->screen = UI_SETTINGS; else if (i == 5) ui->screen = UI_CREDITS; else return UIA_QUIT;
        }
        if (i == 1) {                                                 /* green dot = online, plus the number of invites/requests */
            bool on = ui->online.status == ON_AUTHED;
            DrawCircle((int)(r.x + r.width - 22), (int)(r.y + 25), 7, on ? (Color){ 90, 255, 130, 255 } : (Color){ 120, 120, 140, 255 });
            if (on && inbox_count(&ui->online) > 0) { char b[16]; snprintf(b, sizeof b, "%d", inbox_count(&ui->online) % 100); DrawCircle((int)(r.x + r.width - 54), (int)(r.y + 25), 13, (Color){ 255, 70, 90, 255 }); txt_c(b, r.x + r.width - 54, r.y + 15, 20, WHITE); }
        }
    }
    stats_card(ui, p);
    draw_avatar(ui, p, 90, 620, 34); txt(p->name, 140, 596, 26, WHITE);
    coin_icon(148, 640, 11); char b[32]; snprintf(b, sizeof b, "%d", p->coins); txt(b, 168, 628, 24, UI_GOLD);
    txt(skin_get(p->skin)->name, 900, 640, 24, (Color){ 200, 225, 255, 255 });
    txt("by NAOUFAL EL KORAYCHY", 900, 676, 18, (Color){ 150, 175, 215, 255 });
    return UIA_NONE;
}

static void party_panel(Ui* ui, Audio* a, Online* o);
static UiAction screen_play(Ui* ui, Profile* p, Audio* a) {
    (void)p; party_panel(ui, a, &ui->online);
    txt("PLAY", 60, 40, 60, UI_ACCENT);
    txt("DIFFICULTY", 60, 150, 22, (Color){ 190, 215, 255, 255 });
    for (int i = 0; i < 3; i++) if (button(ui, a, (Rectangle){ 60 + 200 * (float)i, 185, 186, 58 }, LEVELS[i], 26, i == 0 ? (Color){ 90, 255, 130, 255 } : (i == 1 ? (Color){ 255, 220, 80, 255 } : (Color){ 255, 80, 90, 255 }), true, ui->difficulty == i)) ui->difficulty = i;
    txt("MAP", 60, 258, 22, (Color){ 190, 215, 255, 255 });
    if (ui->map_forced) txt("custom map (--map / custom.txt)", 60, 292, 24, UI_GOLD);
    else if (ui->n_maps > 0) {
        if (button(ui, a, (Rectangle){ 60, 288, 54, 50 }, "<", 28, UI_ACCENT, true, false)) ui->map_sel = (ui->map_sel + ui->n_maps) % (ui->n_maps + 1);
        DrawRectangle(122, 288, 280, 50, (Color){ 20, 30, 55, 230 }); DrawRectangleLines(122, 288, 280, 50, (Color){ 90, 140, 220, 255 });
        txt_c(ui->map_sel == 0 ? "RANDOM" : ui->map_names[ui->map_sel - 1], 262, 300, 26, WHITE);
        if (button(ui, a, (Rectangle){ 410, 288, 54, 50 }, ">", 28, UI_ACCENT, true, false)) ui->map_sel = (ui->map_sel + 1) % (ui->n_maps + 1);
    }
    txt("A MATCH = 5 ROUNDS vs 3 bots.", 60, 360, 24, WHITE);
    txt("You can't leave a match before the 5th round ends.", 60, 394, 22, (Color){ 255, 200, 120, 255 });
    txt("Gold coins are scattered on the map: grab up to 30 per match.", 60, 426, 22, UI_GOLD);
    txt("Coins are banked into your wallet when the match completes.", 60, 456, 22, (Color){ 200, 220, 255, 255 });
    if (button(ui, a, (Rectangle){ 60, 500, 420, 76 }, "START MATCH", 34, (Color){ 90, 255, 130, 255 }, true, false)) return UIA_START_MATCH;
    if (button(ui, a, (Rectangle){ 60, 600, 200, 54 }, "BACK", 24, UI_ACCENT, true, false) || IsKeyPressed(KEY_ESCAPE)) ui->screen = UI_MAIN;
    return UIA_NONE;
}

static bool skin_visible(int i, int tab) { return tab == 0 || !strcmp(skin_get(i)->group, TABS[tab]); }

static void screen_shop(Ui* ui, Profile* p, Audio* a) {
    txt("SHOP", 40, 24, 54, UI_ACCENT); coin_icon(280, 52, 15); char b[64]; snprintf(b, sizeof b, "%d", p->coins); txt(b, 304, 36, 32, UI_GOLD);
    for (int i = 0; i < 5; i++) if (button(ui, a, (Rectangle){ 40 + 132 * (float)i, 92, 126, 36 }, TABS[i], 15, UI_ACCENT, true, ui->tab == i)) { ui->tab = i; ui->scroll_row = 0; }
    int vis[SKIN_MAX], n = 0; for (int i = 0; i < skin_count(); i++) if (skin_visible(i, ui->tab)) vis[n++] = i;
    int rows = (n + 2) / 3, max_scroll = rows > 4 ? rows - 4 : 0;
    float wheel = GetMouseWheelMove(); if (wheel < 0 && ui->scroll_row < max_scroll) ui->scroll_row++; if (wheel > 0 && ui->scroll_row > 0) ui->scroll_row--;
    if (ui->scroll_row > max_scroll) ui->scroll_row = max_scroll;
    for (int k = 0; k < n; k++) {
        int row = k / 3 - ui->scroll_row, colm = k % 3; if (row < 0 || row >= 4) continue;
        int si = vis[k]; const Skin* s = skin_get(si); Rectangle r = { 40 + 222 * (float)colm, 144 + 112 * (float)row, 210, 100 };
        bool owned = profile_owns(p, si), eq = p->skin == si, hover = inside(ui, r);
        DrawRectangleRec(r, ui->sel == si ? (Color){ 24, 40, 80, 240 } : (hover ? (Color){ 22, 28, 54, 235 } : (Color){ 10, 14, 30, 220 }));
        DrawRectangleLinesEx(r, ui->sel == si ? 3.0f : 2.0f, ui->sel == si ? UI_ACCENT : (Color){ 60, 80, 120, 255 });
        DrawRectangle((int)r.x + 8, (int)r.y + 8, 14, 84, (Color){ s->body[0], s->body[1], s->body[2], 255 });
        DrawRectangle((int)r.x + 22, (int)r.y + 8, 8, 84, (Color){ s->glow[0], s->glow[1], s->glow[2], 255 });
        txt(s->name, r.x + 42, r.y + 10, 20, WHITE); txt(s->group, r.x + 42, r.y + 36, 14, (Color){ 150, 175, 215, 255 });
        if (eq) txt("EQUIPPED", r.x + 42, r.y + 66, 20, (Color){ 90, 255, 130, 255 });
        else if (owned) txt("OWNED", r.x + 42, r.y + 66, 20, (Color){ 140, 200, 255, 255 });
        else { coin_icon(r.x + 52, r.y + 76, 9); snprintf(b, sizeof b, "%d", s->price); txt(b, r.x + 68, r.y + 64, 22, p->coins >= s->price ? UI_GOLD : (Color){ 200, 90, 90, 255 }); }
        if (hover && ui->click) { ui->sel = si; audio_play(a, SFX_CLICK, 0.5f); }
    }
    if (max_scroll > 0) txt("mouse wheel: scroll", 40, 598, 16, (Color){ 140, 160, 200, 255 });

    const Skin* s = skin_get(ui->sel); bool owned = profile_owns(p, ui->sel);
    txt(s->name, 760, 470, 40, WHITE); txt(s->group, 762, 516, 18, (Color){ 150, 175, 215, 255 });
    if (owned) {
        if (p->skin == ui->sel) txt("EQUIPPED", 762, 560, 26, (Color){ 90, 255, 130, 255 });
        else if (button(ui, a, (Rectangle){ 760, 556, 300, 56 }, "EQUIP", 28, (Color){ 90, 255, 130, 255 }, true, false)) { profile_equip(p, ui->sel); save(p); toast(ui, "Equipped!"); }
    } else {
        snprintf(b, sizeof b, "BUY  -  %d", s->price);
        bool can = p->coins >= s->price;
        if (button(ui, a, (Rectangle){ 760, 556, 300, 56 }, can ? b : "NOT ENOUGH COINS", can ? 28 : 20, UI_GOLD, can, false)) { if (profile_buy(p, ui->sel)) { profile_equip(p, ui->sel); save(p); audio_play(a, SFX_BUY, 0.9f); toast(ui, "Purchased and equipped!"); } }
        if (!can) { snprintf(b, sizeof b, "you need %d more coins - win matches and collect coins", s->price - p->coins); txt(b, 762, 620, 15, (Color){ 220, 150, 120, 255 }); }
    }
    if (button(ui, a, (Rectangle){ 40, 640, 180, 50 }, "BACK", 24, UI_ACCENT, true, false) || IsKeyPressed(KEY_ESCAPE)) ui->screen = UI_MAIN;
}

static void import_avatar(Ui* ui, Profile* p, const char* path) {
    Image img = LoadImage(path);
    if (!img.data) { toast(ui, "Could not read that image"); return; }
    int s = img.width < img.height ? img.width : img.height;
    ImageCrop(&img, (Rectangle){ (float)(img.width - s) * 0.5f, (float)(img.height - s) * 0.5f, (float)s, (float)s });
    ImageResize(&img, 128, 128); ExportImage(img, AVATAR_PATH); UnloadImage(img);
    p->avatar = 100; load_avatar(ui, p); save(p); toast(ui, "Profile picture updated!");
}

static void screen_profile(Ui* ui, Profile* p, Audio* a) {
    txt("PROFILE", 40, 24, 54, UI_ACCENT);
    draw_avatar(ui, p, 190, 260, 90);
    if (button(ui, a, (Rectangle){ 70, 380, 56, 46 }, "<", 28, UI_ACCENT, true, false)) { p->avatar = p->avatar >= 100 ? 7 : (p->avatar + 7) % 8; save(p); }
    if (button(ui, a, (Rectangle){ 254, 380, 56, 46 }, ">", 28, UI_ACCENT, true, false)) { p->avatar = p->avatar >= 100 ? 0 : (p->avatar + 1) % 8; save(p); }
    txt("drag & drop an image file", 70, 446, 18, (Color){ 190, 215, 255, 255 }); txt("onto this window for your own picture", 70, 470, 18, (Color){ 190, 215, 255, 255 });
    if (ui->has_avatar && p->avatar != 100 && button(ui, a, (Rectangle){ 70, 506, 250, 40 }, "USE MY PICTURE", 18, UI_GOLD, true, false)) { p->avatar = 100; save(p); }
    if (IsFileDropped()) { FilePathList f = LoadDroppedFiles(); if (f.count > 0) import_avatar(ui, p, f.paths[0]); UnloadDroppedFiles(f); }

    txt("NAME", 420, 120, 20, (Color){ 190, 215, 255, 255 });
    Rectangle nr = { 420, 150, 440, 54 };
    if (ui->click) ui->name_edit = inside(ui, nr);
    DrawRectangleRec(nr, (Color){ 10, 14, 30, 230 }); DrawRectangleLinesEx(nr, ui->name_edit ? 3.0f : 2.0f, ui->name_edit ? UI_GOLD : UI_ACCENT);
    char shown[64]; snprintf(shown, sizeof shown, "%s%s", p->name, ui->name_edit && ((int)(ui->t * 2) % 2) ? "_" : ""); txt(shown, 436, 160, 32, WHITE);
    if (ui->name_edit) {
        int ch; size_t l = strlen(p->name);
        while ((ch = GetCharPressed()) > 0) if (ch >= 32 && ch < 127 && l < PROFILE_NAME_LEN) { p->name[l++] = (char)ch; p->name[l] = 0; }
        if (IsKeyPressed(KEY_BACKSPACE) && l > 0) p->name[l - 1] = 0;
        if (IsKeyPressed(KEY_ENTER)) { profile_set_name(p, p->name); ui->name_edit = false; save(p); toast(ui, "Name saved"); }
    } else if (ui->click) { profile_set_name(p, p->name); save(p); }

    txt("YOUR ID  (friends will add you with it)", 420, 236, 20, (Color){ 190, 215, 255, 255 });
    DrawRectangle(420, 266, 300, 54, (Color){ 10, 14, 30, 230 }); DrawRectangleLines(420, 266, 300, 54, UI_GOLD); txt(p->id, 436, 276, 32, UI_GOLD);
    if (button(ui, a, (Rectangle){ 736, 266, 124, 54 }, "COPY", 24, UI_GOLD, true, false)) { SetClipboardText(p->id); toast(ui, "ID copied to clipboard"); }

    char b[128];
    txt("STATS", 420, 340, 20, (Color){ 190, 215, 255, 255 });
    snprintf(b, sizeof b, "matches  played %d    won %d    (%d%%)", p->matches_played, p->matches_won, profile_match_winrate(p)); txt(b, 420, 368, 22, WHITE);
    snprintf(b, sizeof b, "rounds   played %d    WON %d    LOST %d    DRAW %d", p->rounds_played, p->rounds_won, p->rounds_lost, p->rounds_drawn); txt(b, 420, 398, 22, WHITE);
    snprintf(b, sizeof b, "round win rate  %d%%", profile_round_winrate(p)); txt(b, 420, 428, 22, (Color){ 90, 255, 130, 255 });
    stats_bar(420, 460, 440, 16, p);
    snprintf(b, sizeof b, "kills  %d     best win streak  %d     longest survival  %.1fs", p->kills, p->best_streak, p->best_survive); txt(b, 420, 488, 20, (Color){ 200, 225, 255, 255 });
    snprintf(b, sizeof b, "coins earned  %d     styles owned  %d / %d", p->lifetime_coins, __builtin_popcount(p->owned), skin_count()); txt(b, 420, 518, 20, UI_GOLD);
    txt(ui->online.status == ON_AUTHED ? "online account: connected (name syncs with the server)" : "tip: ONLINE menu = create your Gmail account + add friends", 420, 560, 18, (Color){ 150, 170, 210, 255 });
    if (button(ui, a, (Rectangle){ 40, 640, 180, 50 }, "BACK", 24, UI_ACCENT, true, false) || (IsKeyPressed(KEY_ESCAPE) && !ui->name_edit)) { ui->screen = UI_MAIN; ui->name_edit = false; profile_set_name(p, p->name); save(p); }
}

static void screen_settings(Ui* ui, Profile* p, Audio* a) {
    txt("SETTINGS", 40, 24, 54, UI_ACCENT);
    struct { const char* name; float* v; float scale; } S[4] = { { "MASTER VOLUME", &p->master, 1 }, { "MUSIC", &p->music, 1 }, { "SOUND FX", &p->sfx, 1 }, { "CAMERA SHAKE", &p->shake, 1.5f } };
    bool changed = false;
    for (int i = 0; i < 4; i++) {
        float y = 130 + 62 * (float)i, v = *S[i].v / S[i].scale; txt(S[i].name, 60, y - 4, 24, WHITE);
        if (slider(ui, i + 1, (Rectangle){ 360, y + 4, 420, 14 }, &v)) { *S[i].v = v * S[i].scale; changed = true; }
        char b[16]; snprintf(b, sizeof b, "%d%%", (int)(v * 100)); txt(b, 810, y - 4, 24, UI_GOLD);
    }
    if (changed) audio_set_volumes(a, p->master, p->music, p->sfx);
    if (ui->down == false && ui->drag_id == 0 && changed == false && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) { save(p); audio_play(a, SFX_COIN, 0.6f); }

    txt("GRAPHICS THEME", 60, 392, 24, WHITE);
    if (button(ui, a, (Rectangle){ 360, 380, 240, 54 }, "RETRO NEON", 24, (Color){ 255, 60, 210, 255 }, true, p->theme == THEME_RETRO)) { p->theme = THEME_RETRO; save(p); }
    if (button(ui, a, (Rectangle){ 620, 380, 240, 54 }, "PS2", 24, (Color){ 120, 160, 255, 255 }, true, p->theme == THEME_PS2)) { p->theme = THEME_PS2; save(p); }
    txt(p->theme == THEME_RETRO ? "glowing bloom, clean neon" : "low-res, dithered, 5-bit colour (PlayStation 2 look)", 360, 442, 18, (Color){ 170, 195, 235, 255 });
    txt("CAMERA", 60, 486, 24, WHITE);
    if (button(ui, a, (Rectangle){ 360, 474, 240, 54 }, "TILT (mouse aim)", 20, UI_ACCENT, true, p->cam_mode == CAM_TILT)) { p->cam_mode = CAM_TILT; save(p); }
    if (button(ui, a, (Rectangle){ 620, 474, 240, 54 }, "CHASE (steer)", 20, UI_ACCENT, true, p->cam_mode == CAM_CHASE)) { p->cam_mode = CAM_CHASE; save(p); }
    txt("FULLSCREEN", 60, 580, 24, WHITE);
    if (button(ui, a, (Rectangle){ 360, 568, 240, 54 }, p->fullscreen ? "ON" : "OFF", 24, UI_ACCENT, true, p->fullscreen)) { p->fullscreen = !p->fullscreen; ToggleFullscreen(); save(p); }
    if (button(ui, a, (Rectangle){ 40, 650, 180, 44 }, "BACK", 22, UI_ACCENT, true, false) || IsKeyPressed(KEY_ESCAPE)) { ui->screen = UI_MAIN; save(p); }
}

/* ---------------- online: text fields + screens ---------------- */
enum { FOC_NONE = 0, FOC_EMAIL, FOC_USER, FOC_CODE, FOC_FRIEND, FOC_SERVER };
enum { FK_EMAIL, FK_NAME, FK_CODE, FK_ID, FK_HOST };
#define COL_GREEN ((Color){ 90, 255, 130, 255 })
#define COL_RED   ((Color){ 255, 90, 100, 255 })
#define COL_DIM   ((Color){ 150, 175, 215, 255 })

static bool kind_accepts(int kind, int ch) {
    if (ch < 32 || ch > 126) return false;
    switch (kind) {
    case FK_EMAIL: return ch != ' ';
    case FK_NAME:  return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == ' ' || ch == '.';
    case FK_CODE:  return ch >= '0' && ch <= '9';
    case FK_HOST:  return ch != ' ';
    default:       return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-';
    }
}
static void field_put(char* buf, int cap, int kind, int ch) {
    size_t l = strlen(buf); if (!kind_accepts(kind, ch) || (int)l + 1 >= cap) return;
    if (kind == FK_ID && ch >= 'a' && ch <= 'z') ch -= 32;
    buf[l] = (char)ch; buf[l + 1] = 0;
}
/* returns true when ENTER is pressed while the field is focused */
static bool field(Ui* ui, int id, Rectangle r, char* buf, int cap, int kind, const char* hint) {
    bool enter = false;
    if (ui->click) { if (inside(ui, r)) ui->focus = id; else if (ui->focus == id) ui->focus = FOC_NONE; }
    bool f = ui->focus == id;
    DrawRectangleRec(r, (Color){ 10, 14, 30, 230 }); DrawRectangleLinesEx(r, f ? 3.0f : 2.0f, f ? UI_GOLD : UI_ACCENT);
    if (f) {
        int ch; while ((ch = GetCharPressed()) > 0) field_put(buf, cap, kind, ch);
        size_t l = strlen(buf); if (IsKeyPressed(KEY_BACKSPACE) && l > 0) buf[l - 1] = 0;
        if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_V)) { const char* c = GetClipboardText(); for (; c && *c; c++) field_put(buf, cap, kind, (unsigned char)*c); }
        if (IsKeyPressed(KEY_ENTER)) enter = true;
    }
    char shown[130]; snprintf(shown, sizeof shown, "%s%s", buf, f && ((int)(ui->t * 2) % 2) ? "_" : "");
    int fs = (int)r.height - 22; if (fs > 28) fs = 28; if (fs < 16) fs = 16;
    while (fs > 14 && MeasureText(shown, fs) > (int)r.width - 24) fs--;
    if (buf[0] || f) txt(shown, r.x + 12, r.y + (r.height - (float)fs) * 0.5f, fs, WHITE);
    else txt(hint, r.x + 12, r.y + (r.height - (float)fs) * 0.5f, fs, (Color){ 110, 125, 160, 255 });
    return enter;
}

static void screen_credits(Ui* ui, Audio* a) {
    txt("CREDITS", 40, 24, 54, UI_ACCENT);
    txt_c("7ABA ARENA", 640, 190, 64, UI_ACCENT);
    txt_c("created, designed & programmed by", 640, 290, 26, (Color){ 190, 215, 255, 255 });
    txt_c("NAOUFAL EL KORAYCHY", 640, 336, 64, UI_GOLD);
    txt_c("Made with C + raylib", 640, 450, 24, WHITE);
    txt_c("Thanks for playing!", 640, 490, 24, COL_GREEN);
    if (button(ui, a, (Rectangle){ 40, 640, 180, 50 }, "BACK", 24, UI_ACCENT, true, false) || IsKeyPressed(KEY_ESCAPE)) ui->screen = UI_MAIN;
}

static void online_header(Ui* ui, Audio* a, Online* o) {
    txt("ONLINE", 40, 24, 54, UI_ACCENT);
    Color sc = o->status == ON_AUTHED ? COL_GREEN : (o->status == ON_OFF ? COL_RED : UI_GOLD);
    DrawCircle(1000, 52, 9, sc); txt(online_status_text(o), 1018, 40, 22, sc);
    char b[128]; snprintf(b, sizeof b, "server  %s:%d", o->host, o->port); txt(b, 40, 86, 16, COL_DIM);
    (void)ui; (void)a;
}

static void online_message(Online* o, float cx, float y) {
    if (o->msg_t > 0 && o->msg[0]) txt_c(o->msg, cx, y, 22, o->msg_err ? COL_RED : COL_GREEN);
}

static void online_login_form(Ui* ui, Profile* p, Audio* a, Online* o) {
    float x = 60;
    if (button(ui, a, (Rectangle){ x, 130, 260, 50 }, "CREATE ACCOUNT", 22, UI_ACCENT, true, !ui->login_mode)) { ui->login_mode = false; }
    if (button(ui, a, (Rectangle){ x + 280, 130, 260, 50 }, "I HAVE AN ACCOUNT", 22, UI_ACCENT, true, ui->login_mode)) { ui->login_mode = true; }
    txt("GMAIL", x, 214, 20, COL_DIM);
    bool e1 = field(ui, FOC_EMAIL, (Rectangle){ x, 242, 540, 54 }, ui->f_email, (int)sizeof ui->f_email, FK_EMAIL, "yourname@gmail.com");
    bool e2 = false;
    if (!ui->login_mode) {
        txt("USERNAME  (how friends see you in the game)", x, 322, 20, COL_DIM);
        if (!ui->f_user[0] && ui->focus != FOC_USER && strcmp(p->name, "Player") != 0) snprintf(ui->f_user, sizeof ui->f_user, "%s", p->name);
        e2 = field(ui, FOC_USER, (Rectangle){ x, 350, 540, 54 }, ui->f_user, (int)sizeof ui->f_user, FK_NAME, "3-20 letters, digits, _ . -");
        if (IsKeyPressed(KEY_TAB)) ui->focus = ui->focus == FOC_EMAIL ? FOC_USER : FOC_EMAIL;
    }
    bool ready = o->net.state == NET_CONNECTED && !o->busy;
    const char* label = ui->login_mode ? "SEND ME A LOGIN CODE" : "CREATE & SEND VERIFICATION CODE";
    if (button(ui, a, (Rectangle){ x, ui->login_mode ? 330 : 440, 540, 60 }, label, 22, COL_GREEN, ready, false) || (ready && (e1 || e2))) {
        if (ui->login_mode) online_login(o, ui->f_email);
        else { profile_set_name(p, ui->f_user); online_register(o, ui->f_email, ui->f_user, p->id); }
    }
    txt("We'll e-mail you a 6-digit code to verify your Gmail.", x, ui->login_mode ? 410 : 520, 18, COL_DIM);
    txt("Your ID is generated for you: friends add you with it.", x, ui->login_mode ? 436 : 546, 18, COL_DIM);
}

static void online_code_form(Ui* ui, Profile* p, Audio* a, Online* o) {
    float x = 60; char b[160];
    snprintf(b, sizeof b, "A 6-digit code was sent to  %s", o->masked); txt(b, x, 140, 26, WHITE);
    txt("Open your Gmail (check Spam too) and type the code here.", x, 180, 20, COL_DIM);
    bool en = field(ui, FOC_CODE, (Rectangle){ x, 230, 300, 70 }, ui->f_code, (int)sizeof ui->f_code, FK_CODE, "000000");
    if (ui->focus == FOC_NONE) ui->focus = FOC_CODE;                       /* code field is always focused */
    bool ready = o->net.state == NET_CONNECTED && !o->busy && strlen(ui->f_code) == 6;
    if (button(ui, a, (Rectangle){ x + 330, 230, 210, 70 }, "VERIFY", 28, COL_GREEN, ready, false) || (ready && en)) { online_verify(o, ui->f_code); }
    if (button(ui, a, (Rectangle){ x, 330, 260, 46 }, "RESEND CODE", 20, UI_GOLD, o->net.state == NET_CONNECTED && !o->busy, false)) {
        ui->f_code[0] = 0; if (ui->login_mode) online_login(o, ui->f_email); else online_register(o, ui->f_email, ui->f_user, p->id);
    }
    if (button(ui, a, (Rectangle){ x + 280, 330, 260, 46 }, "CHANGE E-MAIL", 20, UI_ACCENT, true, false)) { online_cancel_code(o); ui->f_code[0] = 0; ui->focus = FOC_EMAIL; }
}

static void inbox_row(Ui* ui, Rectangle r, const char* tag, const char* name) {
    DrawRectangleRec(r, (Color){ 10, 14, 30, 220 }); DrawRectangleLinesEx(r, 2, (Color){ 60, 80, 120, 255 });
    txt(tag, r.x + 8, r.y + 3, 13, COL_DIM); txt(name, r.x + 8, r.y + 17, 20, WHITE); (void)ui;
}

static void online_hub(Ui* ui, Profile* p, Audio* a, Online* o) {
    (void)p; char b[128];
    /* ===== friends (left) ===== */
    snprintf(b, sizeof b, "FRIENDS  (%d)", o->n_friends); txt(b, 40, 112, 26, WHITE);
    int rows = 7, max_scroll = o->n_friends > rows ? o->n_friends - rows : 0;
    if (inside(ui, (Rectangle){ 40, 150, 600, 380 })) { float w = GetMouseWheelMove(); if (w < 0 && ui->scroll_friends < max_scroll) ui->scroll_friends++; if (w > 0 && ui->scroll_friends > 0) ui->scroll_friends--; }
    if (ui->scroll_friends > max_scroll) ui->scroll_friends = max_scroll;
    if (o->n_friends == 0) { txt("No friends yet.", 60, 190, 22, COL_DIM); txt("Type a friend's ID below, or send him YOUR ID.", 60, 224, 18, COL_DIM); }
    for (int k = 0; k < rows; k++) {
        int i = k + ui->scroll_friends; if (i >= o->n_friends) break;
        Friend* f = &o->friends[i]; Rectangle r = { 40, 150 + 54 * (float)k, 600, 48 };
        DrawRectangleRec(r, (Color){ 10, 14, 30, 220 }); DrawRectangleLinesEx(r, 2, (Color){ 60, 80, 120, 255 });
        DrawCircle((int)r.x + 22, (int)r.y + 24, 8, f->online ? COL_GREEN : (Color){ 110, 110, 130, 255 });
        txt(f->p.name, r.x + 42, r.y + 6, 22, f->online ? WHITE : (Color){ 150, 150, 170, 255 });
        txt(f->party == 1 ? "in your party" : (f->party == 2 ? "in a party" : (f->online ? "online" : "offline")), r.x + 42, r.y + 30, 13, f->party == 1 ? COL_GREEN : COL_DIM);
        bool full = o->n_party >= PARTY_MAX, can = f->online && f->party != 1 && !full;
        if (f->party != 1 && button(ui, a, (Rectangle){ r.x + 380, r.y + 6, 120, 36 }, full ? "FULL" : "INVITE", 18, COL_GREEN, can, false)) online_invite(o, f->p.id);
        bool armed = !strcmp(ui->confirm_id, f->p.id);
        if (button(ui, a, (Rectangle){ r.x + 510, r.y + 6, 80, 36 }, armed ? "SURE?" : "REMOVE", 14, COL_RED, true, armed)) {
            if (armed) { online_unfriend(o, f->p.id); ui->confirm_id[0] = 0; } else snprintf(ui->confirm_id, sizeof ui->confirm_id, "%s", f->p.id);
        }
    }
    if (max_scroll > 0) txt("mouse wheel: scroll", 40, 532, 14, COL_DIM);
    txt("ADD A FRIEND  (paste his ID, e.g. 7A-K3F9Q2XM7)", 40, 552, 18, COL_DIM);
    bool en = field(ui, FOC_FRIEND, (Rectangle){ 40, 578, 420, 46 }, ui->f_friend, (int)sizeof ui->f_friend, FK_ID, "7A-XXXXXXXXX");
    if (button(ui, a, (Rectangle){ 470, 578, 170, 46 }, "SEND REQUEST", 18, UI_GOLD, ui->f_friend[0] != 0, false) || (en && ui->f_friend[0])) { online_add_friend(o, ui->f_friend); ui->f_friend[0] = 0; }
    if (o->n_req_out > 0) { snprintf(b, sizeof b, "pending (sent): %s%s", o->req_out[0].name, o->n_req_out > 1 ? " +more" : ""); txt(b, 40, 628, 14, COL_DIM); }

    /* ===== your ID + party + inbox (right) ===== */
    float x = 680;
    txt("YOUR ID", x, 100, 18, COL_DIM);
    DrawRectangle((int)x, 122, 300, 44, (Color){ 10, 14, 30, 230 }); DrawRectangleLines((int)x, 122, 300, 44, UI_GOLD); txt(o->my_id, x + 12, 130, 28, UI_GOLD);
    if (button(ui, a, (Rectangle){ x + 310, 122, 120, 44 }, "COPY", 20, UI_GOLD, true, false)) { SetClipboardText(o->my_id); toast(ui, "ID copied - send it to your friend"); }
    snprintf(b, sizeof b, "%s", o->my_name); txt(b, x + 444, 130, 24, WHITE);

    snprintf(b, sizeof b, "PARTY  %d / %d", o->n_party, PARTY_MAX); txt(b, x, 184, 26, WHITE);
    bool leader = online_is_leader(o);
    if (o->n_party > 0 && button(ui, a, (Rectangle){ x + 400, 184, 160, 34 }, "LEAVE PARTY", 16, COL_RED, true, false)) online_leave_party(o);
    for (int i = 0; i < PARTY_MAX; i++) {
        Rectangle r = { x, 224 + 46 * (float)i, 560, 40 };
        DrawRectangleRec(r, (Color){ 10, 14, 30, 220 }); DrawRectangleLinesEx(r, 2, i < o->n_party ? UI_ACCENT : (Color){ 50, 60, 90, 255 });
        if (i < o->n_party) {
            txt(o->party[i].name, r.x + 12, r.y + 8, 22, WHITE);
            if (o->party_leader[i]) txt("LEADER", r.x + 300, r.y + 12, 16, UI_GOLD);
            if (!strcmp(o->party[i].id, o->my_id)) txt("(you)", r.x + 240, r.y + 12, 16, COL_DIM);
            else if (leader && button(ui, a, (Rectangle){ r.x + 470, r.y + 4, 80, 32 }, "KICK", 14, COL_RED, true, false)) online_kick(o, o->party[i].id);
        } else txt("empty slot  - invite a friend", r.x + 12, r.y + 11, 18, (Color){ 90, 105, 140, 255 });
    }
    txt("INBOX", x, 420, 26, WHITE);
    int shown = 0; float y = 454;
    for (int i = 0; i < o->n_inv && shown < 4; i++, shown++, y += 44) {
        Rectangle r = { x, y, 560, 40 }; inbox_row(ui, r, "party invite", o->invites[i].name);
        if (button(ui, a, (Rectangle){ r.x + 340, r.y + 4, 100, 32 }, "JOIN", 16, COL_GREEN, true, false)) { online_join(o, o->invites[i].id); break; }
        if (button(ui, a, (Rectangle){ r.x + 450, r.y + 4, 100, 32 }, "REFUSE", 16, COL_RED, true, false)) { online_refuse(o, o->invites[i].id); break; }
    }
    for (int i = 0; i < o->n_req_in && shown < 4; i++, shown++, y += 44) {
        Rectangle r = { x, y, 560, 40 }; inbox_row(ui, r, "friend request", o->req_in[i].name);
        if (button(ui, a, (Rectangle){ r.x + 340, r.y + 4, 100, 32 }, "ACCEPT", 16, COL_GREEN, true, false)) { online_accept(o, o->req_in[i].id); break; }
        if (button(ui, a, (Rectangle){ r.x + 450, r.y + 4, 100, 32 }, "DECLINE", 16, COL_RED, true, false)) { online_decline(o, o->req_in[i].id); break; }
    }
    if (shown == 0) txt("nothing new", x + 4, 462, 18, (Color){ 90, 105, 140, 255 });
}

/* "host:port" -> online.host/port, saved to server.txt (so your friends don't have to edit the file by hand) */
static void apply_server(Ui* ui, const char* text) {
    char tmp[96]; snprintf(tmp, sizeof tmp, "%.95s", text); int port = ONLINE_DEFAULT_PORT;
    char* colon = strrchr(tmp, ':'); if (colon) { *colon = 0; int pt = atoi(colon + 1); if (pt > 0 && pt < 65536) port = pt; }
    if (!tmp[0]) { toast(ui, "Type the server address first  (example: 192.168.1.20:7878)"); return; }
    ui_set_server(ui, tmp, port);
    FILE* f = fopen("server.txt", "w"); if (f) { fprintf(f, "%s:%d\n", tmp, port); fclose(f); }
    online_disconnect(&ui->online); ui->online.retry = 0; online_connect(&ui->online); ui->online.msg[0] = 0;
    snprintf(ui->f_server, sizeof ui->f_server, "%s:%d", tmp, port); toast(ui, "Server address saved - connecting...");
}

static void server_panel(Ui* ui, Audio* a, Online* o) {
    float x = 700;
    DrawRectangle((int)x - 16, 118, 556, 214, (Color){ 6, 10, 24, 200 }); DrawRectangleLines((int)x - 16, 118, 556, 214, (Color){ 60, 80, 120, 255 });
    txt("SERVER ADDRESS", x, 128, 22, WHITE);
    if (!ui->f_server[0] && ui->focus != FOC_SERVER) snprintf(ui->f_server, sizeof ui->f_server, "%s:%d", o->host, o->port);
    bool en = field(ui, FOC_SERVER, (Rectangle){ x, 162, 340, 50 }, ui->f_server, (int)sizeof ui->f_server, FK_HOST, "IP:7878");
    if (button(ui, a, (Rectangle){ x + 350, 162, 170, 50 }, "CONNECT", 22, COL_GREEN, true, false) || en) apply_server(ui, ui->f_server);
    txt("The host (your friend who runs the server)", x, 226, 16, COL_DIM); txt("gives you this address.  Playing alone? keep", x, 248, 16, COL_DIM);
    txt("127.0.0.1:7878 and run the server on this PC.", x, 270, 16, COL_DIM);
    bool ok = o->net.state == NET_CONNECTED;
    Color sc = ok ? COL_GREEN : (o->status == ON_CONNECTING ? UI_GOLD : COL_RED);
    DrawCircle((int)x + 8, 311, 7, sc);
    txt(ok ? "connected to the server" : (o->status == ON_CONNECTING ? "connecting..." : "server not reachable - retrying every 5 s"), x + 24, 302, 18, sc);
}

static void screen_online(Ui* ui, Profile* p, Audio* a) {
    Online* o = &ui->online;
    online_header(ui, a, o);
    switch (o->status) {
    case ON_OFF: case ON_CONNECTING: case ON_LOGIN:
        online_login_form(ui, p, a, o);                                    /* form is always shown, even if the server is off */
        if (o->status != ON_LOGIN) txt(o->status == ON_CONNECTING ? "Connecting to the server..." : "Server offline: you can't create the account yet. Start the server or fix the address  ->", 60, 100, 18, o->status == ON_CONNECTING ? UI_GOLD : COL_RED);
        server_panel(ui, a, o); break;
    case ON_CODE:  online_code_form(ui, p, a, o); break;
    case ON_AUTHED: online_hub(ui, p, a, o); break;
    }
    if (o->status == ON_AUTHED) online_message(o, 930, 640); else online_message(o, 330, 590);
    if (button(ui, a, (Rectangle){ 40, 650, 180, 44 }, "BACK", 22, UI_ACCENT, true, false) || (IsKeyPressed(KEY_ESCAPE) && ui->focus == FOC_NONE)) { ui->screen = UI_MAIN; ui->focus = FOC_NONE; }
    else if (IsKeyPressed(KEY_ESCAPE)) ui->focus = FOC_NONE;
    if (o->status == ON_AUTHED && button(ui, a, (Rectangle){ 240, 650, 180, 44 }, "LOG OUT", 22, COL_RED, true, false)) online_logout(o);
}

/* popup (over every screen except ONLINE): party invitation / new friend request */
static void invite_popup(Ui* ui, Audio* a) {
    Online* o = &ui->online;
    if (o->status != ON_AUTHED || ui->screen == UI_ONLINE || (o->n_inv == 0 && o->n_req_in == 0)) return;
    bool inv = o->n_inv > 0; const Peer* who = inv ? &o->invites[0] : &o->req_in[0];
    Rectangle r = { 880, 14, 380, 112 };
    DrawRectangleRec(r, (Color){ 8, 14, 34, 240 }); DrawRectangleLinesEx(r, 3, inv ? COL_GREEN : UI_GOLD);
    txt(inv ? "PARTY INVITE" : "FRIEND REQUEST", r.x + 14, r.y + 8, 16, inv ? COL_GREEN : UI_GOLD);
    char b[96]; snprintf(b, sizeof b, inv ? "%s invited you" : "%s wants to be friends", who->name); txt(b, r.x + 14, r.y + 30, 24, WHITE);
    if (button(ui, a, (Rectangle){ r.x + 14, r.y + 64, 170, 38 }, inv ? "JOIN PARTY" : "ACCEPT", 18, COL_GREEN, true, false)) { if (inv) online_join(o, who->id); else online_accept(o, who->id); }
    if (button(ui, a, (Rectangle){ r.x + 196, r.y + 64, 170, 38 }, inv ? "REFUSE" : "DECLINE", 18, COL_RED, true, false)) { if (inv) online_refuse(o, who->id); else online_decline(o, who->id); }
}

/* party panel on the PLAY screen */
static void party_panel(Ui* ui, Audio* a, Online* o) {
    float x = 720;
    DrawRectangle((int)x - 16, 130, 540, 330, (Color){ 6, 10, 24, 200 }); DrawRectangleLines((int)x - 16, 130, 540, 330, (Color){ 60, 80, 120, 255 });
    if (o->status != ON_AUTHED) {
        txt("PLAY WITH FRIENDS", x, 146, 26, WHITE);
        txt("Log in (Gmail) to add friends and make a party of up to 4.", x, 190, 18, COL_DIM);
        if (button(ui, a, (Rectangle){ x, 240, 300, 54 }, "LOG IN / SIGN UP", 22, COL_GREEN, true, false)) { ui->screen = UI_ONLINE; ui->focus = FOC_NONE; online_connect(o); }
        return;
    }
    char b[64]; snprintf(b, sizeof b, "YOUR PARTY  %d / %d", o->n_party, PARTY_MAX); txt(b, x, 146, 26, WHITE);
    for (int i = 0; i < PARTY_MAX; i++) {
        Rectangle r = { x, 190 + 46 * (float)i, 480, 40 };
        DrawRectangleRec(r, (Color){ 10, 14, 30, 220 }); DrawRectangleLinesEx(r, 2, i < o->n_party ? UI_ACCENT : (Color){ 50, 60, 90, 255 });
        if (i < o->n_party) { txt(o->party[i].name, r.x + 12, r.y + 8, 22, WHITE); if (o->party_leader[i]) txt("LEADER", r.x + 380, r.y + 12, 16, UI_GOLD); }
        else txt("empty slot", r.x + 12, r.y + 11, 18, (Color){ 90, 105, 140, 255 });
    }
    if (button(ui, a, (Rectangle){ x, 384, 300, 54 }, "INVITE FRIENDS", 22, COL_GREEN, true, false)) { ui->screen = UI_ONLINE; ui->focus = FOC_NONE; }
    if (o->n_party > 0 && button(ui, a, (Rectangle){ x + 316, 384, 164, 54 }, "LEAVE", 20, COL_RED, true, false)) online_leave_party(o);
}

UiAction ui_frame(Ui* ui, Render* R, Profile* p, Audio* a, float dt) {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    ui->t += dt; if (ui->toast_t > 0) ui->toast_t -= dt;
    ui->u = fminf((float)sw / 1280.0f, (float)sh / 720.0f); ui->ox = ((float)sw - 1280.0f * ui->u) * 0.5f; ui->oy = ((float)sh - 720.0f * ui->u) * 0.5f;
    Vector2 m = GetMousePosition(); ui->mx = (m.x - ui->ox) / ui->u; ui->my = (m.y - ui->oy) / ui->u;
    ui->click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT); ui->down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);

    if (ui->online.note_seq != ui->seen_note) { ui->seen_note = ui->online.note_seq; toast(ui, ui->online.note); audio_play(a, SFX_COIN, 0.7f); }
    int preview = ui->screen == UI_SHOP ? ui->sel : p->skin;
    float shift = (ui->screen == UI_MAIN || ui->screen == UI_PLAY || ui->screen == UI_SHOP) ? 1.0f : 0.0f;
    if (ui->screen == UI_PROFILE || ui->screen == UI_SETTINGS || ui->screen == UI_ONLINE || ui->screen == UI_CREDITS) shift = -0.2f;
    render_showroom(R, preview, ui->t, ui->screen == UI_SHOP ? 1.35f : shift);

    DrawRectangle(0, 0, sw, sh, (Color){ 0, 0, 12, ui->screen >= UI_PROFILE ? 190 : 70 });
    Camera2D cam = { { ui->ox, ui->oy }, { 0, 0 }, 0, ui->u };
    BeginMode2D(cam);
    UiAction act = UIA_NONE;
    switch (ui->screen) {
    case UI_MAIN: act = screen_main(ui, p, a); break;
    case UI_PLAY: act = screen_play(ui, p, a); break;
    case UI_SHOP: screen_shop(ui, p, a); break;
    case UI_PROFILE: screen_profile(ui, p, a); break;
    case UI_SETTINGS: screen_settings(ui, p, a); break;
    case UI_ONLINE: screen_online(ui, p, a); break;
    case UI_CREDITS: screen_credits(ui, a); break;
    }
    invite_popup(ui, a);
    if (ui->toast_t > 0) { txt_c(ui->toast, 640, 660, 26, (Color){ 255, 235, 140, 255 }); }
    EndMode2D();
    return act;
}

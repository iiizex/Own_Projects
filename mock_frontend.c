/* mock_frontend.c: kay-lanci l-menu + l-shop + l-profile + l-settings + 5 rounds b "clicks" w "keys" mzyfin, f joj themes w joj cameras. */
#include "../../src/ui.h"
#include "../../src/render.h"
#include "../../src/audio.h"
#include "../../src/game.h"
#include "../../src/profile.h"
#include "../../src/online.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
extern int mock_sw, mock_sh; extern Vector2 mock_mouse; extern bool mock_down, mock_pressed, mock_released, mock_key[512], mock_keydown[512], mock_fullscreen, mock_dropped;
extern int mock_chars[32], mock_nchars; extern float mock_wheel; extern long mock_draw_calls, mock_bad_calls; extern char mock_drop_path[256], mock_clipboard[64];

static int fails = 0, passes = 0;
#define CHECK(c, ...) do { if (c) passes++; else { fails++; printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static Profile P; static Audio audio; static Render R; static Ui ui; static Game* G;
static UiAction frame(void) {                                         /* frame wa7da dyal l-menu */
    online_update(&ui.online, &P, 1.0f / 60.0f);
    UiAction a = ui_frame(&ui, &R, &P, &audio, 1.0f / 60.0f);
    mock_pressed = false; mock_released = false; mock_wheel = 0; memset(mock_key, 0, sizeof mock_key); return a;
}
static UiAction click(float x, float y) {                              /* click f nqta (virtual 1280x720) */
    mock_mouse = (Vector2){ x, y }; frame();
    mock_pressed = true; mock_down = true; UiAction a = frame();
    mock_down = false; mock_released = true; frame(); return a;
}
static void type(const char* s) { for (int i = 0; s[i]; i++) mock_chars[mock_nchars++] = s[i]; frame(); }
static void key(int k) { mock_key[k & 511] = true; frame(); }

static void run_match(int theme, int cam, int level) {
    P.theme = theme; P.cam_mode = cam;
    game_set_level(G, level); G->player_skin = P.skin; game_start_match(G);
    R.cam_init = false; R.paused = false;
    int frames = 0, rounds_done = 0;
    while (!(G->match.over && G->state == ST_OVER) && frames < 60 * 60 * 25) {
        PlayerCmd pc = { render_aim(&R, G), (frames / 90) % 3 == 0 };
        if (frames == 150 && cam == CAM_TILT) {                           /* l-aim dyal l-mouse (ray) */
            Vector2 keep = mock_mouse; float cx = (float)mock_sw * 0.5f, cy = (float)mock_sh * 0.5f;
            mock_mouse = (Vector2){ cx, cy }; Vec2 c0 = render_aim(&R, G);
            mock_mouse = (Vector2){ cx + 250, cy }; Vec2 cr = render_aim(&R, G);
            mock_mouse = (Vector2){ cx, cy - 200 }; Vec2 cu = render_aim(&R, G);
            mock_mouse = keep;
            CHECK(v2_dist(c0, R.cam_target) < 420.0f, "screen centre aims near the camera target (off by %.0f px)", v2_dist(c0, R.cam_target));
            CHECK(cr.x > c0.x + 100.0f && fabsf(cr.y - c0.y) < 150.0f, "mouse to the right -> aim to the right (dx %.0f)", cr.x - c0.x);
            CHECK(cu.y < c0.y - 100.0f, "mouse up -> aim goes up/north (dy %.0f)", cu.y - c0.y);
        }
        if (frames == 400) R.paused = true;                              /* pause test */
        if (frames == 420) R.paused = false;
        if (!R.paused) game_step(G, (1.0f / 60.0f) * render_time_scale(&R), pc);
        render_update(&R, G, 1.0f / 60.0f);
        mock_mouse = (Vector2){ (float)(300 + (frames * 7) % 600), 360 };
        render_match(&R, G); hud_draw(&R, G); frames++;
        if (G->state == ST_OVER && !G->match.over) { game_next_round(G); rounds_done++; }
    }
    CHECK(G->match.over, "match finished after %d frames (rounds advanced %d)", frames, rounds_done + 1);
    CHECK(G->match.coins <= MATCH_COIN_CAP, "coins within cap (%d)", G->match.coins);
}

static int mock_online_port = 17999; static const char* mock_server_log = "mock_server.log";
int main(int argc, char** argv) {
    if (argc > 2) { mock_online_port = atoi(argv[1]); mock_server_log = argv[2]; }
    profile_defaults(&P, 777); P.coins = 5000;
    audio_init(&audio); audio_set_volumes(&audio, P.master, P.music, P.sfx);
    Map m; map_default(&m); G = game_create(&m); snprintf(G->scores_path, 260, "/tmp/mock_scores.txt"); G->bot_count = 3;
    render_init(&R, &audio, &P); ui_init(&ui, &P);

    printf("[menu navigation]\n");
    CHECK(ui.screen == UI_MAIN, "starts on the main menu");
    for (int i = 0; i < 20; i++) frame();
    click(100, 185); CHECK(ui.screen == UI_PLAY, "PLAY opens the play screen");
    click(350, 214); CHECK(ui.difficulty == 1, "difficulty MEDIUM selectable"); click(550, 214); CHECK(ui.difficulty == 2, "difficulty HARD selectable");
    click(160, 607); CHECK(ui.screen == UI_MAIN, "BACK returns to the main menu");

    printf("[shop]\n");
    click(100, 301); CHECK(ui.screen == UI_SHOP, "SHOP opens");
    for (int t = 0; t < 5; t++) { click(60 + 132 * (float)t, 110); frame(); }
    click(60, 110); frame();
    int santa = skin_find("santa"); int coins0 = P.coins;
    click(110 + 0, 190); click(110 + 222, 190); click(110 + 444, 190);                 /* select cards in the first row */
    for (int i = 0; i < skin_count(); i++) { ui.sel = i; frame(); }
    ui.sel = santa; frame(); mock_wheel = -1; frame(); mock_wheel = 1; frame();
    click(900, 584);                                                                   /* BUY */
    CHECK(profile_owns(&P, santa) && P.coins == coins0 - skin_get(santa)->price, "BUY button buys Santa (coins %d -> %d)", coins0, P.coins);
    CHECK(P.skin == santa, "bought style is equipped automatically");
    ui.sel = skin_find("pumpkin"); frame(); click(900, 584); CHECK(profile_owns(&P, skin_find("pumpkin")), "buys Pumpkin");
    ui.sel = 0; frame(); click(900, 584); CHECK(P.skin == 0, "EQUIP button equips an owned style");
    P.coins = 5; ui.sel = skin_find("royal_gold"); for (int i = 0; i < 5; i++) frame(); click(900, 584);
    CHECK(!profile_owns(&P, skin_find("royal_gold")), "cannot buy when too poor"); P.coins = 5000;
    click(130, 665); CHECK(ui.screen == UI_MAIN, "BACK from the shop");

    printf("[profile]\n");
    click(100, 359); CHECK(ui.screen == UI_PROFILE, "PROFILE opens");
    int av = P.avatar; click(98, 400); click(282, 400); CHECK(P.avatar == av, "avatar arrows cycle (back to start after < >)");
    click(600, 177); for (int i = 0; i < 25; i++) key(259);                             /* edit name: clear */
    type("Naoufal"); key(257); CHECK(!strcmp(P.name, "Naoufal"), "name edit works (%s)", P.name);
    click(798, 293); CHECK(!strcmp(mock_clipboard, P.id), "COPY puts the ID in the clipboard (%s)", mock_clipboard);
    mock_dropped = true; snprintf(mock_drop_path, sizeof mock_drop_path, "/tmp/pic.png"); frame(); CHECK(P.avatar == 100 && ui.has_avatar, "dropping an image sets the picture");
    click(130, 665); CHECK(ui.screen == UI_MAIN, "BACK from the profile");

    printf("[settings]\n");
    click(100, 417); CHECK(ui.screen == UI_SETTINGS, "SETTINGS opens");
    mock_mouse = (Vector2){ 360, 141 }; mock_pressed = true; mock_down = true; frame(); mock_pressed = false;
    mock_mouse = (Vector2){ 570, 141 }; frame(); mock_down = false; mock_released = true; frame(); mock_released = false;
    CHECK(fabsf(P.master - 0.5f) < 0.05f, "master slider dragged to ~50%% (%.2f)", P.master);
    click(740, 192 + 62 * 0); click(740, 205); click(740, 390 + 4);
    click(740, 407); CHECK(P.theme == THEME_PS2, "PS2 theme selectable"); click(480, 407); CHECK(P.theme == THEME_RETRO, "RETRO theme selectable");
    click(740, 501); CHECK(P.cam_mode == CAM_CHASE, "chase camera selectable"); click(480, 501); CHECK(P.cam_mode == CAM_TILT, "tilt camera selectable");
    click(480, 595); CHECK(P.fullscreen == mock_fullscreen, "fullscreen toggle");
    click(130, 672); CHECK(ui.screen == UI_MAIN, "BACK from the settings");
    for (int s = 0; s < 3; s++) { mock_sw = s == 1 ? 1920 : (s == 2 ? 800 : 1280); mock_sh = s == 1 ? 1080 : (s == 2 ? 600 : 720); for (int i = 0; i < 30; i++) frame(); }
    mock_sw = 1280; mock_sh = 720;


    printf("[credits]\n");
    click(100, 475); CHECK(ui.screen == UI_CREDITS, "CREDITS opens"); for (int i = 0; i < 10; i++) frame();
    click(130, 665); CHECK(ui.screen == UI_MAIN, "BACK from the credits");

    printf("[online - server unreachable]\n");
    ui_set_server(&ui, "127.0.0.1", 1);                                                  /* port 1: ma-kayn 7ta server */
    click(100, 243); CHECK(ui.screen == UI_ONLINE, "ONLINE opens");
    for (int i = 0; i < 90; i++) { usleep(5000); frame(); }
    CHECK(ui.online.status == ON_OFF && ui.online.msg_err, "unreachable server -> OFFLINE + error (%s)", ui.online.msg);
    CHECK(ui.screen == UI_ONLINE && ui.online.status == ON_OFF, "offline: still on the ONLINE screen");
    click(300, 267); type("offline.test@gmail.com"); CHECK(!strcmp(ui.f_email, "offline.test@gmail.com"), "login/signup form is usable even when the server is offline (%s)", ui.f_email);
    for (int i = 0; i < 30; i++) key(259);
    click(130, 672); CHECK(ui.screen == UI_MAIN, "BACK from online");

    printf("[online - real server on %d]\n", mock_online_port);
    click(100, 243); CHECK(ui.screen == UI_ONLINE, "ONLINE opens again");
    { char addr[64]; snprintf(addr, sizeof addr, "127.0.0.1:%d", mock_online_port);
      click(870, 187); for (int i = 0; i < 40; i++) key(259); type(addr); click(1135, 187);                 /* SERVER ADDRESS + CONNECT */
      CHECK(ui.online.port == mock_online_port, "server address typed in the game is applied (port %d)", ui.online.port);
      FILE* sf = fopen("server.txt", "r"); char ln[64] = ""; if (sf) { if (!fgets(ln, sizeof ln, sf)) ln[0] = 0; fclose(sf); }
      CHECK(strstr(ln, addr) != NULL, "server.txt saved by the game (%s)", ln); }
    for (int i = 0; i < 120 && ui.online.status != ON_LOGIN; i++) { usleep(5000); frame(); }
    CHECK(ui.online.status == ON_LOGIN, "connected -> login form");
    click(300, 267); type("naoufal.test@gmail.com"); click(300, 375); for (int i = 0; i < 20; i++) key(259); type("Naoufal"); key(258);
    CHECK(!strcmp(ui.f_email, "naoufal.test@gmail.com") && !strcmp(ui.f_user, "Naoufal"), "typed e-mail + username (%s / %s)", ui.f_email, ui.f_user);
    click(330, 470);                                                                       /* CREATE & SEND CODE */
    for (int i = 0; i < 120 && ui.online.status != ON_CODE; i++) { usleep(5000); frame(); }
    CHECK(ui.online.status == ON_CODE, "code requested from the UI (%s)", ui.online.msg);
    { char code[16] = ""; FILE* f = fopen(mock_server_log, "r"); char ln[300]; while (f && fgets(ln, sizeof ln, f)) { char* k = strstr(ln, "->  "); if (strstr(ln, "[CODE]") && k) snprintf(code, sizeof code, "%.6s", k + 4); } if (f) fclose(f);
      CHECK(strlen(code) == 6, "server printed the code");
      click(210, 265); type("111111"); click(430, 265);                                    /* wrong code */
      for (int i = 0; i < 60; i++) { usleep(5000); frame(); } CHECK(ui.online.status == ON_CODE && ui.online.msg_err, "wrong code refused (%s)", ui.online.msg);
      for (int i = 0; i < 8; i++) key(259); type(code); click(430, 265); }
    for (int i = 0; i < 120 && ui.online.status != ON_AUTHED; i++) { usleep(5000); frame(); }
    CHECK(ui.online.status == ON_AUTHED, "account verified from the UI (st=%d msg=%s code=[%s] email=%s)", ui.online.status, ui.online.msg, ui.f_code, ui.online.email);
    CHECK(!strcmp(P.name, "Naoufal") && !strcmp(P.id, ui.online.my_id), "profile now has account name + ID (%s %s)", P.name, P.id);
    for (int i = 0; i < 20; i++) frame();
    click(1050, 144); CHECK(!strcmp(mock_clipboard, ui.online.my_id), "COPY puts the account ID in the clipboard");
    click(240, 600); type("7A-ZZZZZZZZZ"); key(257);
    for (int i = 0; i < 60; i++) { usleep(5000); frame(); } CHECK(ui.online.msg_err, "adding an unknown ID shows an error (%s)", ui.online.msg);
    /* friend + party drawing paths with injected data (kol l-boutons) */
    { Online* o = &ui.online; o->n_friends = 3; for (int i = 0; i < 3; i++) { snprintf(o->friends[i].p.id, 13, "7A-FRIEND00%d", i); snprintf(o->friends[i].p.name, 21, "Friend%d", i); o->friends[i].online = i != 1; o->friends[i].party = i == 2 ? 1 : 0; }
      o->n_party = 2; snprintf(o->party[0].id, 13, "%s", o->my_id); snprintf(o->party[0].name, 21, "Naoufal"); o->party_leader[0] = true; snprintf(o->party[1].id, 13, "7A-FRIEND002"); snprintf(o->party[1].name, 21, "Friend2");
      o->n_inv = 1; snprintf(o->invites[0].id, 13, "7A-FRIEND001"); snprintf(o->invites[0].name, 21, "Friend1"); o->n_req_in = 1; snprintf(o->req_in[0].id, 13, "7A-FRIEND009"); snprintf(o->req_in[0].name, 21, "Stranger");
      o->n_req_out = 1; snprintf(o->req_out[0].name, 21, "Sent1");
      for (int i = 0; i < 10; i++) frame();
      click(480, 174); click(590, 174); click(590, 174);                                  /* INVITE / REMOVE x2 */
      click(1160, 201); click(1190, 290); click(1070, 474); click(1180, 474); click(1070, 518); click(1180, 518); }
    for (int i = 0; i < 30; i++) { usleep(5000); frame(); }
    mock_sw = 1920; mock_sh = 1080; for (int i = 0; i < 5; i++) frame(); mock_sw = 1280; mock_sh = 720;
    { Online* o = &ui.online; click(130, 672); CHECK(ui.screen == UI_MAIN, "back to menu with pending invites");
      for (int i = 0; i < 5; i++) frame(); click(979, 97); frame();                                    /* popup: JOIN PARTY */
      click(100, 185); CHECK(ui.screen == UI_PLAY, "PLAY screen with the party panel"); for (int i = 0; i < 5; i++) frame();
      click(870, 411); CHECK(ui.screen == UI_ONLINE, "INVITE FRIENDS goes to the online hub"); (void)o; }
    click(330, 672); frame(); for (int i = 0; i < 60 && ui.online.status == ON_AUTHED; i++) { usleep(5000); frame(); }
    CHECK(ui.online.status == ON_LOGIN, "LOG OUT returns to the login form");
    click(130, 672); CHECK(ui.screen == UI_MAIN, "BACK to the main menu"); online_disconnect(&ui.online); remove("online.sav"); remove("server.txt");

    printf("[start a match from the menu]\n");
    click(100, 185); CHECK(ui.screen == UI_PLAY, "PLAY");
    UiAction act = click(250, 508); CHECK(act == UIA_START_MATCH, "START MATCH returns the start action");

    printf("[full matches: 4 combinations of theme x camera]\n");
    P.skin = santa;
    run_match(THEME_RETRO, CAM_TILT, 2);
    run_match(THEME_PS2, CAM_CHASE, 1);
    run_match(THEME_RETRO, CAM_CHASE, 0);
    run_match(THEME_PS2, CAM_TILT, 2);
    mock_sw = 800; mock_sh = 600; run_match(THEME_RETRO, CAM_TILT, 1); mock_sw = 1280; mock_sh = 720;

    int coins_before = P.coins; profile_bank_match(&P, G->match.coins, true);
    CHECK(P.coins == coins_before + G->match.coins, "banking after the match");
    CHECK(mock_bad_calls == 0, "no NaN/inf ever reached a draw call (%ld bad of %ld calls)", mock_bad_calls, mock_draw_calls);
    remove("avatar.png"); remove("profile.sav");
    render_shutdown(&R); ui_shutdown(&ui); audio_unload(&audio); game_destroy(G);
    printf("\n%d checks passed, %d failed  (%ld mock draw calls)\n", passes, fails, mock_draw_calls);
    return fails ? 1 : 0;
}

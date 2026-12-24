/* ======================================================================
 *  main.c - main loop: MENU (ui.c)  <->  MATCH (game.c + render.c + hud.c)
 *  Match = 5 rounds. ESC/P = pause (you can't leave until the match ends). Coins are added to the wallet only when the match ends.
 *  Command line: arena.exe [--map path.txt] [--bots N] [--server host:port]   (or server.txt: "host:port")
 *  Game by NAOUFAL EL KORAYCHY
 * ====================================================================== */
#include "raylib.h"
#include "config.h"
#include "util.h"
#include "map.h"
#include "game.h"
#include "profile.h"
#include "audio.h"
#include "render.h"
#include "ui.h"
#include "online.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PROFILE_PATH "profile.sav"
typedef enum { APP_MENU, APP_MATCH } AppState;

int main(int argc, char** argv) {
    const char* server_arg = NULL;
    int bots = BOT_COUNT; const char* map_path = NULL; char srv_host[96] = ONLINE_DEFAULT_HOST; int srv_port = ONLINE_DEFAULT_PORT;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--bots") && i + 1 < argc) bots = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--map") && i + 1 < argc) map_path = argv[++i];
        else if (!strcmp(argv[i], "--server") && i + 1 < argc) server_arg = argv[++i];
    }
    if (bots < 1) bots = 1;
    if (bots > MAX_BIKES - 1) bots = MAX_BIKES - 1;
    if (!file_exists("assets/maps/arena.txt")) util_chdir_to_exe();

    static Profile P;
    profile_defaults(&P, (uint32_t)time(NULL) * 2654435761u ^ (uint32_t)clock());
    if (!profile_load(&P, PROFILE_PATH)) profile_save(&P, PROFILE_PATH);       /* first run: creates a new profile (new ID) */

    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "7ABA ARENA");
    SetExitKey(KEY_NULL);                                                      /* ESC = pause/back, not quit */
    SetTargetFPS(120);
    if (P.fullscreen) ToggleFullscreen();

    static Audio audio; audio_init(&audio); audio_set_volumes(&audio, P.master, P.music, P.sfx);

    static Map map; char err[160] = "";
    const char* path = map_path ? map_path : (file_exists("assets/maps/custom.txt") ? "assets/maps/custom.txt" : NULL);
    if (!path || !map_load_file(&map, path, err, sizeof err)) {
        if (path) fprintf(stderr, "map '%s' rejected: %s  -> using the built-in map\n", path, err);
        map_default(&map);
    }
    Game* g = game_create(&map);
    g->bot_count = bots; if (g->bot_count + 1 > map.n_spawns) g->bot_count = map.n_spawns - 1;
    stats_load(g);

    static Render R; render_init(&R, &audio, &P);
    static Ui ui; ui_init(&ui, &P);
    ui.map_forced = path != NULL;                                              /* --map or custom.txt => no map is picked */
    {   FilePathList ml = LoadDirectoryFilesEx("assets/maps", ".txt", false);   /* every map in assets/maps: each .txt shows up in the menu */
        for (unsigned i = 0; i < ml.count && ui.n_maps < 48; i++) {
            const char* nm = GetFileNameWithoutExt(ml.paths[i]);
            if (!strcmp(nm, "custom") || !strcmp(nm, "example_small")) continue;
            snprintf(ui.map_paths[ui.n_maps], sizeof ui.map_paths[0], "%s", ml.paths[i]);
            snprintf(ui.map_names[ui.n_maps], sizeof ui.map_names[0], "%s", nm);
            for (char* q = ui.map_names[ui.n_maps]; *q; q++) { if (*q == '_') *q = ' '; else if (*q >= 'a' && *q <= 'z') *q = (char)(*q - 32); }
            ui.n_maps++;
        }
        UnloadDirectoryFiles(ml); }
    {   /* server address: --server  >  server.txt  >  127.0.0.1:7878 */
        char line[128] = ""; if (!server_arg) { FILE* sf = fopen("server.txt", "r"); if (sf) { if (fgets(line, sizeof line, sf)) server_arg = line; fclose(sf); } }
        if (server_arg) { char tmp[128]; snprintf(tmp, sizeof tmp, "%s", server_arg); size_t l = strlen(tmp); while (l > 0 && (tmp[l - 1] == '\n' || tmp[l - 1] == '\r' || tmp[l - 1] == ' ')) tmp[--l] = 0;
            char* colon = strrchr(tmp, ':'); if (colon) { *colon = 0; int pt = atoi(colon + 1); if (pt > 0 && pt < 65536) srv_port = pt; }
            if (tmp[0]) snprintf(srv_host, sizeof srv_host, "%s", tmp); }
        ui_set_server(&ui, srv_host, srv_port);
        if (ui.online.token[0]) online_connect(&ui.online);                        /* saved session: auto-login */
    }
    AppState app = APP_MENU;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime(); if (dt > 1.0f / 30.0f) dt = 1.0f / 30.0f;
        audio_update(&audio);
        if (IsKeyPressed(KEY_N)) audio_next_track(&audio);
        online_update(&ui.online, &P, dt);
        if (ui.online.profile_dirty) { ui.online.profile_dirty = false; profile_save(&P, PROFILE_PATH); }

        if (app == APP_MENU) {
            BeginDrawing(); ClearBackground(BLACK);
            UiAction act = ui_frame(&ui, &R, &P, &audio, dt);
            audio_draw_now_playing(&audio);
            EndDrawing();
            if (act == UIA_QUIT) break;
            if (act == UIA_START_MATCH) {
                if (!ui.map_forced && ui.n_maps > 0) {                                  /* pick the map (RANDOM = any) */
                    int sel = ui.map_sel > 0 ? ui.map_sel : 1 + GetRandomValue(0, ui.n_maps - 1);
                    static Map nm; char e2[160] = "";
                    if (map_load_file(&nm, ui.map_paths[sel - 1], e2, sizeof e2)) game_set_map(g, &nm);
                    else fprintf(stderr, "map '%s' rejected: %s\n", ui.map_paths[sel - 1], e2);
                }
                g->bot_count = bots; if (g->bot_count + 1 > g->map.n_spawns) g->bot_count = g->map.n_spawns - 1;
                game_set_level(g, ui.difficulty); g->player_skin = P.skin; game_start_match(g);
                R.cam_init = false; R.paused = false; R.trauma = 0; R.slowmo = 0; app = APP_MATCH;
            }
            continue;
        }

        /* ---- match ---- */
        if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) R.paused = !R.paused;
        if (IsKeyPressed(KEY_C)) { P.cam_mode = P.cam_mode == CAM_TILT ? CAM_CHASE : CAM_TILT; profile_save(&P, PROFILE_PATH); }
        if (IsKeyPressed(KEY_F) || IsKeyPressed(KEY_F11)) { ToggleFullscreen(); P.fullscreen = IsWindowFullscreen(); profile_save(&P, PROFILE_PATH); }
        if (g->state == ST_OVER && !R.paused && (IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
            if (g->match.over) {                                                /* match over: coins go into the wallet */
                int earned = g->match.coins;
                profile_bank_match(&P, earned, g->match.won > g->match.lost); profile_save(&P, PROFILE_PATH); stats_save(g);
                snprintf(ui.toast, sizeof ui.toast, "+%d coins banked!", earned); ui.toast_t = 3.5f; ui.screen = UI_MAIN;
                app = APP_MENU; continue;
            }
            game_next_round(g);
        }

        bool chase = P.cam_mode == CAM_CHASE;
        PlayerCmd pc = { render_aim(&R, g), IsKeyDown(KEY_SPACE) || IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_LEFT_SHIFT), 0.0f, chase };
        if (chase) pc.steer = render_steer(&R); else R.steer_in = 0.0f;
        bool was_over = g->state == ST_OVER;
        if (!R.paused) game_step(g, dt * render_time_scale(&R), pc);
        if (!was_over && g->state == ST_OVER) {                                 /* round over: stats are recorded in the profile (win/lose/draw, kills, streak) */
            profile_bank_round(&P, g->result == RES_WIN ? ROUND_WIN : (g->result == RES_LOSE ? ROUND_LOSE : ROUND_DRAW), g->bikes[0].kills, g->bikes[0].alive_time);
            profile_save(&P, PROFILE_PATH);
            if (g->match.over) audio_voice(&audio, g->match.won > g->match.lost ? VO_MATCH_WON : VO_MATCH_LOST, 2.2f);
        }
        render_update(&R, g, dt);

        BeginDrawing(); ClearBackground(BLACK);
        render_match(&R, g);
        hud_draw(&R, g);
        audio_draw_now_playing(&audio);
        EndDrawing();
    }
    profile_save(&P, PROFILE_PATH); stats_save(g);
    online_disconnect(&ui.online);
    ui_shutdown(&ui); render_shutdown(&R); audio_unload(&audio); game_destroy(g);
    CloseWindow();
    return 0;
}

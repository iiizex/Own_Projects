#include "map.h"
#include "default_map.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void set_err(char* err, int cap, const char* msg) { if (err && cap > 0) snprintf(err, (size_t)cap, "%s", msg); }

/* tile (r,c) -> center in pixels */
static Vec2 tile_center(int r, int c) { return v2((c + 0.5f) * TILE, (r + 0.5f) * TILE); }

static int spawn_cmp_center;   /* (fine: single-threaded) */
static Vec2 spawn_center;
static int cmp_spawn_angle(const void* a, const void* b) {
    const Spawn* x = (const Spawn*)a; const Spawn* y = (const Spawn*)b;
    float ax = atan2f(x->pos.y - spawn_center.y, x->pos.x - spawn_center.x);
    float ay = atan2f(y->pos.y - spawn_center.y, y->pos.x - spawn_center.x);
    (void)spawn_cmp_center;
    return ax < ay ? -1 : (ax > ay ? 1 : 0);
}

static void build_rects(Map* m) {
    static bool used[MAP_MAX_ROWS][MAP_MAX_COLS];
    memset(used, 0, sizeof used);
    m->n_walls = 0;
    for (int r = 0; r < m->rows; r++) for (int c = 0; c < m->cols; c++) {
        if (m->tile[r][c] != '#' || used[r][c]) continue;
        int c1 = c; while (c1 + 1 < m->cols && m->tile[r][c1 + 1] == '#' && !used[r][c1 + 1]) c1++;
        int r1 = r;
        for (;;) {                                         /* extend downward while the whole row is '#' */
            if (r1 + 1 >= m->rows) break;
            bool ok = true;
            for (int k = c; k <= c1; k++) if (m->tile[r1 + 1][k] != '#' || used[r1 + 1][k]) { ok = false; break; }
            if (!ok) break;
            r1++;
        }
        for (int rr = r; rr <= r1; rr++) for (int cc = c; cc <= c1; cc++) used[rr][cc] = true;
        if (m->n_walls < MAX_WALL_RECTS) {
            WallRect* w = &m->walls[m->n_walls++];
            w->r = (Rect){ c * (float)TILE, r * (float)TILE, (c1 - c + 1) * (float)TILE, (r1 - r + 1) * (float)TILE }; w->kind = 0;
        }
    }
    for (int r = 0; r < m->rows; r++) for (int c = 0; c < m->cols; c++) if (m->tile[r][c] == 'o' && m->n_walls < MAX_WALL_RECTS) {
        WallRect* w = &m->walls[m->n_walls++];
        float s = TILE * 0.5f;
        w->r = (Rect){ c * (float)TILE + (TILE - s) * 0.5f, r * (float)TILE + (TILE - s) * 0.5f, s, s }; w->kind = 1;
    }
}

/* are all spawns/pads reachable from each other? (flood fill over non-'#' tiles) */
static bool connected(const Map* m, char* err, int cap) {
    static bool seen[MAP_MAX_ROWS][MAP_MAX_COLS];
    static int q[MAP_MAX_ROWS * MAP_MAX_COLS];
    memset(seen, 0, sizeof seen);
    int sr = -1, sc = -1;
    for (int r = 0; r < m->rows && sr < 0; r++) for (int c = 0; c < m->cols; c++) if (m->tile[r][c] == 'S') { sr = r; sc = c; break; }
    int qh = 0, qt = 0; q[qt++] = sr * MAP_MAX_COLS + sc; seen[sr][sc] = true;
    while (qh < qt) {
        int cur = q[qh++], r = cur / MAP_MAX_COLS, c = cur % MAP_MAX_COLS;
        const int dr[4] = { 1, -1, 0, 0 }, dc[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) {
            int nr = r + dr[k], nc = c + dc[k];
            if (nr < 0 || nc < 0 || nr >= m->rows || nc >= m->cols || seen[nr][nc] || m->tile[nr][nc] == '#') continue;
            seen[nr][nc] = true; q[qt++] = nr * MAP_MAX_COLS + nc;
        }
    }
    int free_total = 0, free_seen = 0;
    for (int r = 0; r < m->rows; r++) for (int c = 0; c < m->cols; c++) if (m->tile[r][c] != '#') { free_total++; if (seen[r][c]) free_seen++; }
    for (int r = 0; r < m->rows; r++) for (int c = 0; c < m->cols; c++)
        if ((m->tile[r][c] == 'S' || m->tile[r][c] == '+') && !seen[r][c]) { set_err(err, cap, "a spawn or pad is walled off (not reachable)"); return false; }
    if (free_seen * 100 < free_total * 90) { set_err(err, cap, "more than 10% of the free tiles are sealed off"); return false; }
    return true;
}

bool map_load_lines(Map* m, const char* const* lines, int n_lines, const char* name, char* err, int err_cap) {
    memset(m, 0, sizeof *m);
    snprintf(m->name, sizeof m->name, "%s", name ? name : "map");
    if (n_lines < 5 || n_lines > MAP_MAX_ROWS) { set_err(err, err_cap, "map must have 5..48 rows"); return false; }
    int cols = 0;
    for (int r = 0; r < n_lines; r++) { int l = (int)strlen(lines[r]); if (l > cols) cols = l; }
    if (cols < 5 || cols > MAP_MAX_COLS) { set_err(err, err_cap, "map must have 5..64 columns"); return false; }
    m->rows = n_lines; m->cols = cols; m->w = (float)cols * TILE; m->h = (float)n_lines * TILE;
    for (int r = 0; r < m->rows; r++) for (int c = 0; c < cols; c++) {
        char ch = c < (int)strlen(lines[r]) ? lines[r][c] : '.';
        if (ch == ' ') ch = '.';
        if (ch != '#' && ch != 'o' && ch != '+' && ch != 'S' && ch != '.') { set_err(err, err_cap, "unknown character in map (allowed: # o + S .)"); return false; }
        m->tile[r][c] = ch;
        if (ch == 'S' && m->n_spawns < MAX_SPAWNS) { m->spawns[m->n_spawns].pos = tile_center(r, c); m->n_spawns++; }
        if (ch == '+' && m->n_pads < MAX_PADS) m->pads[m->n_pads++] = tile_center(r, c);
    }
    if (m->n_spawns < 2) { set_err(err, err_cap, "map needs at least 2 spawns (S)"); return false; }
    Vec2 ctr = v2(m->w * 0.5f, m->h * 0.5f);
    for (int i = 0; i < m->n_spawns; i++) m->spawns[i].angle = atan2f(ctr.y - m->spawns[i].pos.y, ctr.x - m->spawns[i].pos.x);
    spawn_center = ctr; qsort(m->spawns, (size_t)m->n_spawns, sizeof(Spawn), cmp_spawn_angle);
    if (!connected(m, err, err_cap)) return false;
    build_rects(m);
    return true;
}

bool map_load_file(Map* m, const char* path, char* err, int err_cap) {
    FILE* f = fopen(path, "rb");
    if (!f) { set_err(err, err_cap, "cannot open file"); return false; }
    static char buf[MAP_MAX_ROWS][MAP_MAX_COLS + 8]; const char* lines[MAP_MAX_ROWS]; int n = 0;
    while (n < MAP_MAX_ROWS && fgets(buf[n], MAP_MAX_COLS + 8, f)) {
        size_t l = strlen(buf[n]); while (l > 0 && (buf[n][l - 1] == '\n' || buf[n][l - 1] == '\r')) buf[n][--l] = 0;
        if (l == 0) continue;
        lines[n] = buf[n]; n++;
    }
    fclose(f);
    return map_load_lines(m, lines, n, path, err, err_cap);
}

void map_default(Map* m) {
    char err[128] = "";
    if (!map_load_lines(m, DEFAULT_MAP, DEFAULT_MAP_ROWS, "arena", err, sizeof err)) { fprintf(stderr, "built-in map is broken: %s\n", err); abort(); }
}

int map_pick_spawns(const Map* m, int n, Rng* rng, int* out_idx) {
    if (n > m->n_spawns) n = m->n_spawns;
    int offset = (int)(rng_next(rng) % (uint32_t)m->n_spawns);
    for (int i = 0; i < n; i++) out_idx[i] = (offset + (i * m->n_spawns) / n) % m->n_spawns;   /* evenly spaced */
    return n;
}

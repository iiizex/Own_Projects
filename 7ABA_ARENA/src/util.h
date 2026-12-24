#ifndef UTIL_H
#define UTIL_H
/* Small math + random + file helpers. No raylib, so it's easy to test. */
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef PI
#define PI 3.14159265358979323846f
#endif

typedef struct { float x, y; } Vec2;
typedef struct { float x, y, w, h; } Rect;

static inline Vec2  v2(float x, float y) { Vec2 v = { x, y }; return v; }
static inline Vec2  v2_add(Vec2 a, Vec2 b) { return v2(a.x + b.x, a.y + b.y); }
static inline Vec2  v2_sub(Vec2 a, Vec2 b) { return v2(a.x - b.x, a.y - b.y); }
static inline Vec2  v2_scale(Vec2 a, float s) { return v2(a.x * s, a.y * s); }
static inline float v2_dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
static inline float v2_len(Vec2 a) { return sqrtf(a.x * a.x + a.y * a.y); }
static inline float v2_dist(Vec2 a, Vec2 b) { return v2_len(v2_sub(a, b)); }
static inline Vec2  v2_dir(float angle) { return v2(cosf(angle), sinf(angle)); }
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline bool  rect_contains(Rect r, Vec2 p) { return p.x >= r.x && p.y >= r.y && p.x < r.x + r.w && p.y < r.y + r.h; }

float wrap_pi(float a);                                   /* angle in [-PI, PI]                    */
float approachf(float cur, float target, float step);     /* approach target by step                */
float turn_toward(float cur, float target, float max_step); /* turn toward target, capped              */

/* xorshift32: same result on any PC */
typedef struct { uint32_t s; } Rng;
void     rng_seed(Rng* r, uint32_t seed);
uint32_t rng_next(Rng* r);
float    rng_float(Rng* r);                               /* [0,1) */
float    rng_range(Rng* r, float lo, float hi);

bool file_exists(const char* path);
void util_chdir_to_exe(void);                              /* so the game finds assets/ no matter where it is launched from */
#endif

#include "util.h"
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
  #include <windows.h>
#else
  #include <unistd.h>
#endif

float wrap_pi(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
float approachf(float cur, float target, float step) {
    if (cur < target) { cur += step; return cur > target ? target : cur; }
    cur -= step; return cur < target ? target : cur;
}
float turn_toward(float cur, float target, float max_step) {
    float d = wrap_pi(target - cur);
    if (d > max_step) d = max_step;
    if (d < -max_step) d = -max_step;
    return wrap_pi(cur + d);
}

void rng_seed(Rng* r, uint32_t seed) { r->s = seed ? seed : 0x9E3779B9u; }
uint32_t rng_next(Rng* r) { uint32_t x = r->s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return r->s = x; }
float rng_float(Rng* r) { return (float)(rng_next(r) >> 8) * (1.0f / 16777216.0f); }
float rng_range(Rng* r, float lo, float hi) { return lo + (hi - lo) * rng_float(r); }

bool file_exists(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    fclose(f); return true;
}

void util_chdir_to_exe(void) {
#ifdef _WIN32
    char buf[MAX_PATH]; DWORD n = GetModuleFileNameA(NULL, buf, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    char* s = strrchr(buf, '\\'); if (!s) return; *s = 0;
    SetCurrentDirectoryA(buf);
#elif defined(__linux__)
    char buf[4096]; ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    if (n <= 0) return;
    buf[n] = 0;
    char* s = strrchr(buf, '/'); if (!s) return; *s = 0;
    if (chdir(buf) != 0) { /* ignore */ }
#endif
}

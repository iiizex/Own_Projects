#include "audio.h"
#include "util.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 22050

/* tone: wave 0 sine, 1 square, 2 saw, 3 noise; f0 -> f1 (sweep); fills buffer b based on "t0" and "dur" */
static void add_tone(float* b, int n, float t0, float dur, float f0, float f1, int wave, float vol, float decay) {
    int s0 = (int)(t0 * SR), cnt = (int)(dur * SR); float phase = 0, lp = 0; unsigned rs = 12345u + (unsigned)s0;
    for (int i = 0; i < cnt && s0 + i < n; i++) {
        float t = (float)i / (float)SR, k = (float)i / (float)(cnt > 1 ? cnt - 1 : 1);
        float f = f0 + (f1 - f0) * k; phase += 2.0f * PI * f / (float)SR;
        float v;
        if (wave == 0) v = sinf(phase);
        else if (wave == 1) v = sinf(phase) >= 0 ? 0.6f : -0.6f;
        else if (wave == 2) v = 2.0f * (phase / (2.0f * PI) - floorf(phase / (2.0f * PI) + 0.5f));
        else { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; float nz = ((float)(rs & 0xFFFF) / 32768.0f) - 1.0f; lp += (nz - lp) * 0.35f; v = lp; }
        float env = expf(-decay * t) * fminf(1.0f, t / 0.004f);
        b[s0 + i] += v * env * vol;
    }
}
static Sound make_sound(const float* buf, int n) {
    Wave w; w.frameCount = (unsigned)n; w.sampleRate = SR; w.sampleSize = 16; w.channels = 1;
    short* d = (short*)MemAlloc((unsigned)n * sizeof(short)); w.data = d;
    for (int i = 0; i < n; i++) d[i] = (short)(clampf(buf[i], -1.0f, 1.0f) * 30000.0f);
    Sound s = LoadSoundFromWave(w); UnloadWave(w); return s;
}
static Sound synth(Sfx id) {
    float dur = 1.0f; int n = (int)(dur * SR); float* b = (float*)calloc((size_t)n, sizeof(float));
    switch (id) {
    case SFX_COIN:  add_tone(b, n, 0.00f, 0.08f, 988, 988, 0, 0.45f, 6); add_tone(b, n, 0.07f, 0.30f, 1319, 1319, 0, 0.45f, 9); break;
    case SFX_CRASH: add_tone(b, n, 0, 0.9f, 0, 0, 3, 1.1f, 4.5f); add_tone(b, n, 0, 0.6f, 90, 28, 0, 0.9f, 5); add_tone(b, n, 0.02f, 0.4f, 300, 60, 2, 0.25f, 9); break;
    case SFX_BOOST: add_tone(b, n, 0, 0.5f, 150, 700, 2, 0.28f, 3); add_tone(b, n, 0, 0.5f, 0, 0, 3, 0.22f, 3.5f); break;
    case SFX_PAD:   add_tone(b, n, 0, 0.35f, 500, 1500, 0, 0.4f, 4); add_tone(b, n, 0, 0.35f, 750, 2250, 0, 0.18f, 4); break;
    case SFX_GO:    add_tone(b, n, 0, 0.35f, 880, 880, 1, 0.3f, 5); break;
    case SFX_WIN: { float nt[4] = { 523, 659, 784, 1047 }; for (int i = 0; i < 4; i++) add_tone(b, n, (float)i * 0.11f, i == 3 ? 0.5f : 0.14f, nt[i], nt[i], 1, 0.28f, i == 3 ? 4 : 10); } break;
    case SFX_LOSE:  add_tone(b, n, 0, 0.7f, 330, 110, 2, 0.3f, 3); break;
    case SFX_CLICK: add_tone(b, n, 0, 0.03f, 1800, 1500, 1, 0.3f, 60); break;
    case SFX_BUY:   add_tone(b, n, 0, 0.5f, 784, 784, 0, 0.3f, 6); add_tone(b, n, 0.06f, 0.5f, 988, 988, 0, 0.3f, 6); add_tone(b, n, 0.12f, 0.6f, 1319, 1319, 0, 0.3f, 5); break;
    default: break;
    }
    Sound s = make_sound(b, n); free(b); return s;
}

static bool find_in(const char* dir, const char* base, const char* const* exts, char* out, size_t cap) {
    for (int i = 0; exts[i]; i++) { snprintf(out, cap, "%s/%s%s", dir, base, exts[i]); if (file_exists(out)) return true; }
    return false;
}
static bool find(const char* base, const char* const* exts, char* out, size_t cap) {
    return find_in("assets/sfx", base, exts, out, cap) || find_in("assets/sounds", base, exts, out, cap);
}

static void shuffle_order(Audio* a, int keep_first_not) {            /* Fisher-Yates; on reshuffle, the first track must differ from the previous one */
    for (int i = 0; i < a->n_tracks; i++) a->order[i] = i;
    for (int i = a->n_tracks - 1; i > 0; i--) { int j = GetRandomValue(0, i), t = a->order[i]; a->order[i] = a->order[j]; a->order[j] = t; }
    if (a->n_tracks > 1 && keep_first_not >= 0 && a->order[0] == keep_first_not) { int t = a->order[0]; a->order[0] = a->order[1]; a->order[1] = t; }
}
static void start_track(Audio* a) {                                  /* starts a->order[a->pos]; if it fails, tries the next one */
    for (int tries = 0; tries < a->n_tracks; tries++) {
        if (a->has_music) { StopMusicStream(a->music); UnloadMusicStream(a->music); a->has_music = false; }
        const char* path = a->tracks.paths[a->order[a->pos]];
        a->music = LoadMusicStream(path);
        if (a->music.frameCount > 0) {
            a->has_music = true; a->music.looping = (a->n_tracks == 1);
            SetMusicVolume(a->music, a->music_vol); PlayMusicStream(a->music);
            snprintf(a->now_playing, sizeof a->now_playing, "%s", GetFileNameWithoutExt(path));
            for (char* p = a->now_playing; *p; p++) if (*p == '_') *p = ' ';
            a->np_t = 6.0f; return;
        }
        a->pos = (a->pos + 1) % a->n_tracks;
    }
}
void audio_next_track(Audio* a) {
    if (!a->ok || a->n_tracks == 0) return;
    int last = a->order[a->pos];
    if (++a->pos >= a->n_tracks) { a->pos = 0; shuffle_order(a, last); }
    start_track(a);
}

void audio_init(Audio* a) {
    memset(a, 0, sizeof *a);
    InitAudioDevice(); a->ok = IsAudioDeviceReady();
    if (!a->ok) return;
    a->music_vol = 0.6f; a->sfx_vol = 0.8f;
    static const char* const names[SFX_COUNT] = { "crash", "boost", "pad", "go", "win", "lose", "coin", "click", "buy" };
    static const char* const sfx[] = { ".wav", ".ogg", ".mp3", NULL };
    char path[256];
    for (int i = 0; i < SFX_COUNT; i++) {
        if (find(names[i], sfx, path, sizeof path)) { a->snd[i] = LoadSound(path); if (a->snd[i].frameCount > 0) continue; }
        a->snd[i] = synth((Sfx)i);
    }
    if (find("engine", sfx, path, sizeof path)) { a->eng = LoadMusicStream(path); a->has_eng = a->eng.frameCount > 0; }
    if (find("boost_loop", sfx, path, sizeof path)) { a->boostl = LoadMusicStream(path); a->has_boostl = a->boostl.frameCount > 0; }
    if (a->has_eng) { a->eng.looping = true; SetMusicVolume(a->eng, 0); PlayMusicStream(a->eng); }
    if (a->has_boostl) { a->boostl.looping = true; SetMusicVolume(a->boostl, 0); PlayMusicStream(a->boostl); }
    static const char* const vnames[VO_COUNT] = { "voice_dead", "voice_won", "voice_draw", "voice_go", "voice_match_won", "voice_match_lost" };
    for (int i = 0; i < VO_COUNT; i++) {
        if (find_in("assets/voice", vnames[i], sfx, path, sizeof path)) { a->voice[i] = LoadSound(path); a->has_voice[i] = a->voice[i].frameCount > 0; }
    }
    /* music: assets/music folder (shuffle). Fallback to the old file assets/sounds/music.* */
    a->tracks = LoadDirectoryFilesEx("assets/music", ".mp3;.ogg;.wav", false);
    a->n_tracks = (int)a->tracks.count > MAX_TRACKS ? MAX_TRACKS : (int)a->tracks.count;
    if (a->n_tracks > 0) { SetRandomSeed((unsigned)time(NULL)); shuffle_order(a, -1); start_track(a); }
    else {
        static const char* const mus[] = { ".ogg", ".mp3", ".wav", NULL };
        if (find_in("assets/sounds", "music", mus, path, sizeof path)) {
            a->music = LoadMusicStream(path); a->has_music = a->music.frameCount > 0;
            if (a->has_music) { a->music.looping = true; SetMusicVolume(a->music, a->music_vol); PlayMusicStream(a->music); }
        }
    }
}
void audio_unload(Audio* a) {
    if (!a->ok) return;
    for (int i = 0; i < SFX_COUNT; i++) UnloadSound(a->snd[i]);
    for (int i = 0; i < VO_COUNT; i++) if (a->has_voice[i]) UnloadSound(a->voice[i]);
    if (a->has_music) UnloadMusicStream(a->music);
    if (a->has_eng) UnloadMusicStream(a->eng);
    if (a->has_boostl) UnloadMusicStream(a->boostl);
    UnloadDirectoryFiles(a->tracks);
    CloseAudioDevice();
}
void audio_set_volumes(Audio* a, float master, float music, float sfx) {
    if (!a->ok) return;
    SetMasterVolume(clampf(master, 0, 1)); a->music_vol = clampf(music, 0, 1); a->sfx_vol = clampf(sfx, 0, 1);
    if (a->has_music) SetMusicVolume(a->music, a->music_vol);
}
void audio_play(const Audio* a, Sfx id, float volume) {
    if (!a->ok) return;
    SetSoundVolume(a->snd[id], clampf(volume, 0, 1) * a->sfx_vol); PlaySound(a->snd[id]);
}
void audio_voice(Audio* a, Voice id, float delay) {
    if (!a->ok || !a->has_voice[id]) return;
    for (int i = 0; i < 4; i++) if (a->vq[i].id == 0) { a->vq[i].id = (int)id + 1; a->vq[i].t = delay; return; }
}
void audio_engine(Audio* a, bool on, float speed01, bool boosting) {
    if (!a->ok) return;
    a->eng_req = on; a->eng_boost = boosting; a->eng_pitch = 0.8f + 0.5f * clampf(speed01, 0.0f, 1.6f);
}
static void engine_update(Audio* a, float dt) {                    /* fast fade: engine = motor, boost = boost_loop only */
    float k = clampf(dt * 10.0f, 0.0f, 1.0f);
    float te = (a->eng_req && !a->eng_boost) ? 0.38f : 0.0f, tb = (a->eng_req && a->eng_boost) ? 0.55f : 0.0f;
    a->eng_v += (te - a->eng_v) * k; a->boost_v += (tb - a->boost_v) * k;
    if (a->has_eng) { UpdateMusicStream(a->eng); SetMusicVolume(a->eng, a->eng_v * a->sfx_vol); SetMusicPitch(a->eng, a->eng_pitch > 0 ? a->eng_pitch : 1.0f); }
    if (a->has_boostl) { UpdateMusicStream(a->boostl); SetMusicVolume(a->boostl, a->boost_v * a->sfx_vol); SetMusicPitch(a->boostl, 0.92f + 0.38f * clampf(a->boost_t / 1.6f, 0.0f, 1.0f)); }
    if (a->eng_req && a->eng_boost) a->boost_t += dt; else a->boost_t = 0.0f;   /* boosting raises the pitch (rev) the longer it lasts */
    a->eng_req = false;                                           /* if not requested again, it goes silent (menu / pause) */
}
void audio_update(Audio* a) {
    if (!a->ok) return;
    float dt = GetFrameTime();
    if (a->np_t > 0) a->np_t -= dt;
    engine_update(a, dt);
    if (a->has_music) {
        UpdateMusicStream(a->music);
        if (a->n_tracks > 1 && !IsMusicStreamPlaying(a->music)) audio_next_track(a);   /* when the song ends => next one */
    }
    for (int i = 0; i < 4; i++) if (a->vq[i].id) {
        a->vq[i].t -= dt;
        if (a->vq[i].t <= 0) { int v = a->vq[i].id - 1; a->vq[i].id = 0; SetSoundVolume(a->voice[v], a->sfx_vol > 0 ? 1.0f : 0.0f); PlaySound(a->voice[v]); }
    }
}
void audio_draw_now_playing(const Audio* a) {
    if (!a->ok || !a->has_music || a->np_t <= 0 || !a->now_playing[0]) return;
    float al = a->np_t < 1.0f ? a->np_t : 1.0f; char buf[128];
    snprintf(buf, sizeof buf, "Now playing: %s   [N] next", a->now_playing);
    int w = MeasureText(buf, 18), x = GetScreenWidth() - w - 22, y = GetScreenHeight() - 38;
    DrawRectangle(x - 10, y - 6, w + 20, 30, Fade(BLACK, 0.55f * al));
    DrawText(buf, x, y, 18, Fade((Color){ 255, 220, 90, 255 }, al));
}

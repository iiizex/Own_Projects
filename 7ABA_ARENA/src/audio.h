#ifndef AUDIO_H
#define AUDIO_H
/* Sfx: assets/sfx/<name>.wav|ogg|mp3 (else assets/sounds/, else synthesized in code).
 * Music: every file in assets/music/ (mp3/ogg/wav) plays in random (shuffle) order. Voice: assets/voice/. */
#include "raylib.h"
#include <stdbool.h>

typedef enum { SFX_CRASH, SFX_BOOST, SFX_PAD, SFX_GO, SFX_WIN, SFX_LOSE, SFX_COIN, SFX_CLICK, SFX_BUY, SFX_COUNT } Sfx;

/* Voice-over (any accent works): assets/voice/<name>.wav|ogg|mp3. If the file is missing => silence (no synth fallback). */
typedef enum { VO_DEAD, VO_WON, VO_DRAW, VO_GO, VO_MATCH_WON, VO_MATCH_LOST, VO_COUNT } Voice;

#define MAX_TRACKS 256
typedef struct {
    Sound snd[SFX_COUNT]; Music music; bool has_music, ok;
    float music_vol, sfx_vol;
    FilePathList tracks; int order[MAX_TRACKS], n_tracks, pos;   /* playlist: assets/music: mp3 / ogg / wav, shuffle */
    char now_playing[96]; float np_t;                            /* song name + timer (HUD) */
    Sound voice[VO_COUNT]; bool has_voice[VO_COUNT];
    Music eng, boostl; bool has_eng, has_boostl; float eng_v, boost_v, boost_t; bool eng_req, eng_boost; float eng_pitch; /* motor: loop is always ON; while boosting only the boost sound plays */
    struct { int id; float t; } vq[4];                           /* voice delayed queue */
} Audio;

void audio_init(Audio* a);
void audio_unload(Audio* a);
void audio_set_volumes(Audio* a, float master, float music, float sfx);
void audio_play(const Audio* a, Sfx id, float volume);
void audio_update(Audio* a);
void audio_voice(Audio* a, Voice id, float delay);   /* plays the voice once after "delay" seconds */
void audio_draw_now_playing(const Audio* a);         /* "♪ name" at the top right for 6s after each song starts (ASCII) */
void audio_engine(Audio* a, bool on, float speed01, bool boosting);   /* every frame in a match: on = engine running */
void audio_next_track(Audio* a);                     /* N key */
#endif

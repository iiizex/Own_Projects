#ifndef AUDIO_H
#define AUDIO_H
/* Sfx: assets/sfx/<smiya>.wav|ogg|mp3 (sinon assets/sounds/, sinon synth b l-kod).
 * Music: kol l-fichiers f assets/music/ (mp3/ogg/wav) kat-t3awd random (shuffle). Voice: assets/voice/. */
#include "raylib.h"
#include <stdbool.h>

typedef enum { SFX_CRASH, SFX_BOOST, SFX_PAD, SFX_GO, SFX_WIN, SFX_LOSE, SFX_COIN, SFX_CLICK, SFX_BUY, SFX_COUNT } Sfx;

/* Voice-over (ta mn l-lehja dyalk): assets/voice/<smiya>.wav|ogg|mp3. Ila ma-kaynch l-file => skot (ma kayn synth). */
typedef enum { VO_DEAD, VO_WON, VO_DRAW, VO_GO, VO_MATCH_WON, VO_MATCH_LOST, VO_COUNT } Voice;

#define MAX_TRACKS 256
typedef struct {
    Sound snd[SFX_COUNT]; Music music; bool has_music, ok;
    float music_vol, sfx_vol;
    FilePathList tracks; int order[MAX_TRACKS], n_tracks, pos;   /* playlist: assets/music: mp3 / ogg / wav, shuffle */
    char now_playing[96]; float np_t;                            /* smiya dyal l-ghnya + timer (HUD) */
    Sound voice[VO_COUNT]; bool has_voice[VO_COUNT];
    Music eng, boostl; bool has_eng, has_boostl; float eng_v, boost_v, boost_t; bool eng_req, eng_boost; float eng_pitch; /* motor: loop dima ON, w mli kat-boosti ghir son d boost */
    struct { int id; float t; } vq[4];                           /* voice delayed queue */
} Audio;

void audio_init(Audio* a);
void audio_unload(Audio* a);
void audio_set_volumes(Audio* a, float master, float music, float sfx);
void audio_play(const Audio* a, Sfx id, float volume);
void audio_update(Audio* a);
void audio_voice(Audio* a, Voice id, float delay);   /* kayqra l-voice morra mn b3d "delay" tawani */
void audio_draw_now_playing(const Audio* a);         /* "♪ smiya" f l-ras l-ymin 6s mn b3d kol ghnya (ASCII) */
void audio_engine(Audio* a, bool on, float speed01, bool boosting);   /* kol frame f l-match: on = l-moto khddama */
void audio_next_track(Audio* a);                     /* touche N */
#endif

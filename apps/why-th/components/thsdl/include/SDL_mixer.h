// The part of SDL_mixer 2 that CorsixTH uses (thsdl_mixer.c). SPDX-License-Identifier: MIT
#pragma once
#include "SDL.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SDL_MIXER_MAJOR_VERSION 2
#define SDL_MIXER_MINOR_VERSION 8
#define SDL_MIXER_PATCHLEVEL    0
#define MIX_MAX_VOLUME          128
#define MIX_DEFAULT_FREQUENCY   44100
#define MIX_DEFAULT_CHANNELS    2
#define MIX_DEFAULT_FORMAT      0x8010
#define AUDIO_S16SYS            0x8010
#define AUDIO_S16LSB            0x8010
#define AUDIO_U8                0x0008
#define MIX_CHANNEL_POST        (-2)

typedef struct Mix_Chunk {
    int    allocated;
    Uint8 *abuf;    // signed 16 bit mono samples at the output rate
    Uint32 alen;    // bytes
    Uint8  volume;  // 0..128
} Mix_Chunk;
typedef struct _Mix_Music Mix_Music;
typedef void (*Mix_EffectFunc_t)(int chan, void *stream, int len, void *udata);
typedef void (*Mix_EffectDone_t)(int chan, void *udata);

int         Mix_OpenAudio(int frequency, Uint16 format, int channels, int chunksize);
void        Mix_CloseAudio(void);
int         Mix_QuerySpec(int *frequency, Uint16 *format, int *channels);
const char *Mix_GetError(void);
int         Mix_AllocateChannels(int numchans);
void        Mix_ChannelFinished(void (*channel_finished)(int channel));
Mix_Chunk  *Mix_LoadWAV_RW(SDL_RWops *src, int freesrc);
Mix_Chunk  *Mix_QuickLoad_RAW(Uint8 *mem, Uint32 len);
void        Mix_FreeChunk(Mix_Chunk *chunk);
int         Mix_VolumeChunk(Mix_Chunk *chunk, int volume);
int         Mix_Volume(int channel, int volume);
int         Mix_PlayChannel(int channel, Mix_Chunk *chunk, int loops);
int         Mix_HaltChannel(int channel);
void        Mix_Pause(int channel);
void        Mix_Resume(int channel);
int         Mix_Paused(int channel);
int         Mix_RegisterEffect(int chan, Mix_EffectFunc_t f, Mix_EffectDone_t d, void *arg);
int         Mix_UnregisterAllEffects(int channel);
int         Mix_SetSoundFonts(const char *paths);
Mix_Music  *Mix_LoadMUS_RW(SDL_RWops *src, int freesrc);
void        Mix_FreeMusic(Mix_Music *music);
int         Mix_PlayMusic(Mix_Music *music, int loops);
int         Mix_VolumeMusic(int volume);
void        Mix_PauseMusic(void);
void        Mix_ResumeMusic(void);
int         Mix_PausedMusic(void);
int         Mix_HaltMusic(void);
void        Mix_HookMusicFinished(void (*music_finished)(void));

#ifdef __cplusplus
}
#endif

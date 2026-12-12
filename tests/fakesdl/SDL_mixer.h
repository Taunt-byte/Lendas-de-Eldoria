#pragma once
#include "SDL.h"
typedef struct Mix_Chunk Mix_Chunk; typedef struct _Mix_Music Mix_Music;
#define MIX_INIT_OGG 0x10
#define MIX_DEFAULT_FORMAT 0x8010
int Mix_Init(int); void Mix_Quit(void); int Mix_OpenAudio(int, Uint16, int, int); void Mix_CloseAudio(void);
int Mix_AllocateChannels(int); Mix_Chunk *Mix_LoadWAV(const char*); Mix_Music *Mix_LoadMUS(const char*);
void Mix_FreeChunk(Mix_Chunk*); void Mix_FreeMusic(Mix_Music*); int Mix_PlayChannel(int, Mix_Chunk*, int);
int Mix_FadeInMusic(Mix_Music*, int, int); int Mix_FadeOutMusic(int); int Mix_HaltMusic(void); int Mix_HaltChannel(int);
int Mix_VolumeMusic(int); int Mix_Volume(int, int);
#define Mix_GetError SDL_GetError

#pragma once
#include "SDL.h"
#define IMG_INIT_PNG 0x2
int IMG_Init(int); void IMG_Quit(void); SDL_Texture *IMG_LoadTexture(SDL_Renderer*, const char*);
#define IMG_GetError SDL_GetError

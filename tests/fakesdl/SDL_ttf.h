#pragma once
#include "SDL.h"
typedef struct _TTF_Font TTF_Font;
#define TTF_HINTING_LIGHT 1
int TTF_Init(void); void TTF_Quit(void); TTF_Font *TTF_OpenFont(const char*, int); void TTF_CloseFont(TTF_Font*);
void TTF_SetFontHinting(TTF_Font*, int); int TTF_FontLineSkip(const TTF_Font*); int TTF_SizeUTF8(TTF_Font*, const char*, int*, int*);
SDL_Surface *TTF_RenderUTF8_Blended(TTF_Font*, const char*, SDL_Color);
#define TTF_GetError SDL_GetError

#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
typedef uint8_t Uint8; typedef uint16_t Uint16; typedef uint32_t Uint32; typedef int32_t Sint32; typedef uint64_t Uint64; typedef int64_t Sint64;
typedef enum { SDL_FALSE = 0, SDL_TRUE = 1 } SDL_bool;
typedef enum {
 SDL_SCANCODE_UNKNOWN=0,SDL_SCANCODE_A=4,SDL_SCANCODE_D=7,SDL_SCANCODE_E=8,SDL_SCANCODE_I=12,SDL_SCANCODE_J=13,SDL_SCANCODE_K=14,
 SDL_SCANCODE_P=19,SDL_SCANCODE_Q=20,SDL_SCANCODE_S=22,SDL_SCANCODE_W=26,
 SDL_SCANCODE_RETURN=40,SDL_SCANCODE_ESCAPE=41,SDL_SCANCODE_BACKSPACE=42,SDL_SCANCODE_TAB=43,SDL_SCANCODE_SPACE=44,
 SDL_SCANCODE_F3=60,SDL_SCANCODE_F11=68,SDL_SCANCODE_RIGHT=79,SDL_SCANCODE_LEFT=80,SDL_SCANCODE_DOWN=81,SDL_SCANCODE_UP=82,
 SDL_SCANCODE_LSHIFT=225,SDL_SCANCODE_RSHIFT=229,SDL_NUM_SCANCODES=512 } SDL_Scancode;
typedef struct { SDL_Scancode scancode; int sym; Uint16 mod; Uint32 unused; } SDL_Keysym;
typedef struct { Uint32 type; Uint32 timestamp; Uint32 windowID; Uint8 state; Uint8 repeat; Uint8 p2,p3; SDL_Keysym keysym; } SDL_KeyboardEvent;
typedef struct { Uint32 type; Uint32 timestamp; Uint32 windowID; Uint8 event; Uint8 p1,p2,p3; Sint32 data1, data2; } SDL_WindowEvent;
typedef union { Uint32 type; SDL_KeyboardEvent key; SDL_WindowEvent window; Uint8 padding[56]; } SDL_Event;
enum { SDL_QUIT=0x100, SDL_WINDOWEVENT=0x200, SDL_KEYDOWN=0x300, SDL_KEYUP };
enum { SDL_WINDOWEVENT_FOCUS_LOST=13 };
#define SDL_INIT_TIMER 0x1u
#define SDL_INIT_AUDIO 0x10u
#define SDL_INIT_VIDEO 0x20u
#define SDL_WINDOW_FULLSCREEN_DESKTOP 0x1001u
#define SDL_WINDOW_SHOWN 0x4u
#define SDL_WINDOW_RESIZABLE 0x20u
#define SDL_WINDOW_ALLOW_HIGHDPI 0x2000u
#define SDL_WINDOWPOS_CENTERED 0x2FFF0000u
#define SDL_RENDERER_SOFTWARE 1u
#define SDL_RENDERER_ACCELERATED 2u
#define SDL_RENDERER_PRESENTVSYNC 4u
#define SDL_RENDERER_TARGETTEXTURE 8u
#define SDL_HINT_RENDER_SCALE_QUALITY "SDL_RENDER_SCALE_QUALITY"
#define SDL_MESSAGEBOX_ERROR 0x10u
#define SDL_PIXELFORMAT_RGBA32 0x16762004u
typedef enum { SDL_BLENDMODE_NONE=0, SDL_BLENDMODE_BLEND=1 } SDL_BlendMode;
typedef enum { SDL_FLIP_NONE=0, SDL_FLIP_HORIZONTAL=1, SDL_FLIP_VERTICAL=2 } SDL_RendererFlip;
enum { SDL_LOG_CATEGORY_APPLICATION = 0 };
typedef struct SDL_Window SDL_Window; typedef struct SDL_Renderer SDL_Renderer; typedef struct SDL_Texture SDL_Texture;
typedef struct SDL_RWops SDL_RWops;
typedef struct { int x,y,w,h; } SDL_Rect;
typedef struct { float x,y,w,h; } SDL_FRect;
typedef struct { int x,y; } SDL_Point;
typedef struct { Uint8 r,g,b,a; } SDL_Color;
typedef struct { Uint32 format; } SDL_PixelFormat;
typedef struct { Uint32 flags; SDL_PixelFormat *format; int w,h; int pitch; void *pixels; char fake_tag[600]; } SDL_Surface;
#define SDL_min(x, y) (((x) < (y)) ? (x) : (y))
#define SDL_max(x, y) (((x) > (y)) ? (x) : (y))
int SDL_Init(Uint32); void SDL_Quit(void); const char *SDL_GetError(void);
void SDL_Log(const char *fmt, ...); void SDL_LogWarn(int, const char *fmt, ...); void SDL_LogError(int, const char *fmt, ...);
char *SDL_GetBasePath(void); void SDL_free(void*); void *SDL_malloc(size_t); char *SDL_strdup(const char*);
int SDL_strcasecmp(const char*, const char*); size_t SDL_strlcpy(char*, const char*, size_t);
void *SDL_memset(void*, int, size_t); void *SDL_memcpy(void*, const void*, size_t);
int SDL_snprintf(char*, size_t, const char*, ...); int SDL_atoi(const char*); Sint64 SDL_strtoll(const char*, char**, int); double SDL_strtod(const char*, char**);
float SDL_floorf(float);
SDL_Window *SDL_CreateWindow(const char*, int, int, int, int, Uint32); void SDL_SetWindowMinimumSize(SDL_Window*, int, int);
void SDL_DestroyWindow(SDL_Window*); int SDL_SetWindowFullscreen(SDL_Window*, Uint32);
SDL_bool SDL_SetHint(const char*, const char*);
SDL_Renderer *SDL_CreateRenderer(SDL_Window*, int, Uint32); void SDL_DestroyRenderer(SDL_Renderer*);
int SDL_RenderSetLogicalSize(SDL_Renderer*, int, int); int SDL_RenderSetIntegerScale(SDL_Renderer*, SDL_bool);
void SDL_RenderGetScale(SDL_Renderer*, float*, float*);
int SDL_SetRenderDrawBlendMode(SDL_Renderer*, SDL_BlendMode); int SDL_SetRenderDrawColor(SDL_Renderer*, Uint8, Uint8, Uint8, Uint8);
int SDL_RenderClear(SDL_Renderer*); void SDL_RenderPresent(SDL_Renderer*);
int SDL_RenderFillRect(SDL_Renderer*, const SDL_Rect*); int SDL_RenderDrawRect(SDL_Renderer*, const SDL_Rect*);
int SDL_RenderCopy(SDL_Renderer*, SDL_Texture*, const SDL_Rect*, const SDL_Rect*);
int SDL_RenderCopyEx(SDL_Renderer*, SDL_Texture*, const SDL_Rect*, const SDL_Rect*, const double, const SDL_Point*, const SDL_RendererFlip);
int SDL_RenderCopyF(SDL_Renderer*, SDL_Texture*, const SDL_Rect*, const SDL_FRect*);
SDL_Surface *SDL_CreateRGBSurfaceWithFormat(Uint32, int, int, int, Uint32); void SDL_FreeSurface(SDL_Surface*);
Uint32 SDL_MapRGBA(const SDL_PixelFormat*, Uint8, Uint8, Uint8, Uint8);
SDL_Texture *SDL_CreateTextureFromSurface(SDL_Renderer*, SDL_Surface*); void SDL_DestroyTexture(SDL_Texture*);
int SDL_SetTextureColorMod(SDL_Texture*, Uint8, Uint8, Uint8); int SDL_SetTextureAlphaMod(SDL_Texture*, Uint8);
int SDL_SetTextureBlendMode(SDL_Texture*, SDL_BlendMode);
SDL_RWops *SDL_RWFromFile(const char*, const char*); Sint64 SDL_RWsize(SDL_RWops*); size_t SDL_RWread(SDL_RWops*, void*, size_t, size_t); int SDL_RWclose(SDL_RWops*);
int SDL_PollEvent(SDL_Event*); const Uint8 *SDL_GetKeyboardState(int*); const char *SDL_GetScancodeName(SDL_Scancode);
Uint32 SDL_GetTicks(void); Uint64 SDL_GetPerformanceCounter(void); Uint64 SDL_GetPerformanceFrequency(void); void SDL_Delay(Uint32);
int SDL_ShowSimpleMessageBox(Uint32, const char*, const char*, SDL_Window*);

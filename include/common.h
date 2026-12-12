#ifndef ELDORIA_COMMON_H
#define ELDORIA_COMMON_H

/*
 * Definicoes compartilhadas por todos os modulos:
 * resolucao interna, tamanho de tile, direcoes e funcoes matematicas.
 */

#include <SDL.h>
#include <stdbool.h>
#include <stdlib.h>

#define GAME_TITLE      "Lendas de Eldoria"
#define GAME_VERSION    "1.0.0"

/* Resolucao interna em pixel art: 480x270 escala perfeito para 1080p (x4) */
#define VIRTUAL_WIDTH   480
#define VIRTUAL_HEIGHT  270
#define TILE_SIZE       16

#define TICK_RATE       60
#define TICK_DT         (1.0f / TICK_RATE)

#define ARRAY_LEN(a)    ((int)(sizeof(a) / sizeof((a)[0])))

typedef enum Direction {
    DIR_DOWN = 0,
    DIR_UP,
    DIR_LEFT,
    DIR_RIGHT,
    DIR_COUNT
} Direction;

/* Teste de colisao usado por Player/Enemy/NPC sem conhecer o World */
typedef bool (*CollisionFn)(void *ctx, float x, float y, float w, float h);

static inline float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline int clampi(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline float lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

static inline float rand_float(float lo, float hi)
{
    return lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
}

static inline int rand_int(int lo, int hi) /* inclusivo */
{
    return lo + rand() % (hi - lo + 1);
}

static inline bool rects_overlap(float ax, float ay, float aw, float ah,
                                 float bx, float by, float bw, float bh)
{
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

static inline float dir_dx(Direction d)
{
    return d == DIR_LEFT ? -1.0f : (d == DIR_RIGHT ? 1.0f : 0.0f);
}

static inline float dir_dy(Direction d)
{
    return d == DIR_UP ? -1.0f : (d == DIR_DOWN ? 1.0f : 0.0f);
}

static inline Direction dir_from_vector(float dx, float dy)
{
    float ax = dx < 0 ? -dx : dx;
    float ay = dy < 0 ? -dy : dy;
    if (ax > ay) return dx < 0 ? DIR_LEFT : DIR_RIGHT;
    return dy < 0 ? DIR_UP : DIR_DOWN;
}

Direction dir_from_name(const char *name);  /* "down", "up", "left", "right" */
const char *dir_name(Direction d);

#endif /* ELDORIA_COMMON_H */

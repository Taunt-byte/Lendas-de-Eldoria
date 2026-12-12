#ifndef ELDORIA_CAMERA_H
#define ELDORIA_CAMERA_H

#include "common.h"

/*
 * Modulo Camera
 * Segue um alvo com suavizacao, respeita os limites do mapa e
 * aplica tremor (screen shake) em impactos.
 * x/y = canto superior esquerdo da visao, em pixels do mundo.
 */

typedef struct Camera {
    float x, y;
    float prev_x, prev_y;        /* para interpolar entre ticks */
    float shake_time;
    float shake_strength;
    float shake_x, shake_y;
} Camera;

/* Posiciona instantaneamente centrada em (cx, cy). */
void camera_snap(Camera *cam, float cx, float cy, int world_w, int world_h);

/* Avanca a suavizacao e o tremor (chamar a cada tick). */
void camera_update(Camera *cam, float cx, float cy, int world_w, int world_h, float dt);

void camera_shake(Camera *cam, float strength, float duration);

/* Deslocamento final em pixels inteiros para desenhar o mundo. */
void camera_offset(const Camera *cam, float alpha, int *out_x, int *out_y);

#endif /* ELDORIA_CAMERA_H */

#include "camera.h"

#include <math.h>

#define CAMERA_FOLLOW_SPEED 8.0f   /* quanto maior, mais "grudada" */

static void clamp_to_world(float *x, float *y, int world_w, int world_h)
{
    /* Mapa menor que a tela: centraliza */
    if (world_w <= VIRTUAL_WIDTH) {
        *x = (float)(world_w - VIRTUAL_WIDTH) / 2.0f;
    } else {
        *x = clampf(*x, 0.0f, (float)(world_w - VIRTUAL_WIDTH));
    }
    if (world_h <= VIRTUAL_HEIGHT) {
        *y = (float)(world_h - VIRTUAL_HEIGHT) / 2.0f;
    } else {
        *y = clampf(*y, 0.0f, (float)(world_h - VIRTUAL_HEIGHT));
    }
}

void camera_snap(Camera *cam, float cx, float cy, int world_w, int world_h)
{
    cam->x = cx - VIRTUAL_WIDTH / 2.0f;
    cam->y = cy - VIRTUAL_HEIGHT / 2.0f;
    clamp_to_world(&cam->x, &cam->y, world_w, world_h);
    cam->prev_x = cam->x;
    cam->prev_y = cam->y;
    cam->shake_time = 0.0f;
    cam->shake_x = cam->shake_y = 0.0f;
}

void camera_update(Camera *cam, float cx, float cy, int world_w, int world_h, float dt)
{
    cam->prev_x = cam->x;
    cam->prev_y = cam->y;

    float target_x = cx - VIRTUAL_WIDTH / 2.0f;
    float target_y = cy - VIRTUAL_HEIGHT / 2.0f;
    float t = 1.0f - expf(-CAMERA_FOLLOW_SPEED * dt);   /* suavizacao independente de FPS */
    cam->x += (target_x - cam->x) * t;
    cam->y += (target_y - cam->y) * t;
    clamp_to_world(&cam->x, &cam->y, world_w, world_h);

    if (cam->shake_time > 0.0f) {
        cam->shake_time -= dt;
        cam->shake_x = rand_float(-cam->shake_strength, cam->shake_strength);
        cam->shake_y = rand_float(-cam->shake_strength, cam->shake_strength);
    } else {
        cam->shake_x = cam->shake_y = 0.0f;
    }
}

void camera_shake(Camera *cam, float strength, float duration)
{
    if (strength >= cam->shake_strength || cam->shake_time <= 0.0f) {
        cam->shake_strength = strength;
    }
    if (duration > cam->shake_time) {
        cam->shake_time = duration;
    }
}

void camera_offset(const Camera *cam, float alpha, int *out_x, int *out_y)
{
    float x = lerpf(cam->prev_x, cam->x, alpha) + cam->shake_x;
    float y = lerpf(cam->prev_y, cam->y, alpha) + cam->shake_y;
    *out_x = (int)floorf(x);
    *out_y = (int)floorf(y);
}

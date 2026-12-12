#include "animation.h"

#include <stddef.h>

void animator_restart(Animator *anim, const AnimClip *clip)
{
    anim->clip = clip;
    anim->frame = 0;
    anim->timer = 0.0f;
    anim->finished = false;
}

void animator_play(Animator *anim, const AnimClip *clip)
{
    if (anim->clip != clip) {
        animator_restart(anim, clip);
    }
}

void animator_update(Animator *anim, float dt)
{
    const AnimClip *clip = anim->clip;
    if (clip == NULL || clip->frame_count <= 1 || clip->fps <= 0.0f || anim->finished) {
        return;
    }
    anim->timer += dt;
    float frame_time = 1.0f / clip->fps;
    while (anim->timer >= frame_time) {
        anim->timer -= frame_time;
        anim->frame++;
        if (anim->frame >= clip->frame_count) {
            if (clip->loop) {
                anim->frame = 0;
            } else {
                anim->frame = clip->frame_count - 1;
                anim->finished = true;
                break;
            }
        }
    }
}

int animator_column(const Animator *anim)
{
    return anim->clip != NULL ? anim->clip->first_col + anim->frame : 0;
}

int animator_row(const Animator *anim)
{
    return anim->clip != NULL ? anim->clip->row : 0;
}

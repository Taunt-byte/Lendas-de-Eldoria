#ifndef ELDORIA_ANIMATION_H
#define ELDORIA_ANIMATION_H

#include <stdbool.h>

/*
 * Modulo Animation
 * Um AnimClip descreve uma sequencia de quadros numa linha da sprite sheet.
 * Um Animator toca um clip e informa qual coluna desenhar.
 * Os clips sao dados constantes; cada entidade tem seu proprio Animator.
 */

typedef struct AnimClip {
    int   row;           /* linha na sprite sheet */
    int   first_col;     /* coluna do primeiro quadro */
    int   frame_count;
    float fps;
    bool  loop;
} AnimClip;

typedef struct Animator {
    const AnimClip *clip;
    int   frame;
    float timer;
    bool  finished;
} Animator;

/* Troca de clip; so reinicia se for diferente do atual. */
void animator_play(Animator *anim, const AnimClip *clip);

/* Sempre reinicia do primeiro quadro. */
void animator_restart(Animator *anim, const AnimClip *clip);

void animator_update(Animator *anim, float dt);

int animator_column(const Animator *anim);
int animator_row(const Animator *anim);

#endif /* ELDORIA_ANIMATION_H */

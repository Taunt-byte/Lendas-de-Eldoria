#ifndef ELDORIA_COMBAT_H
#define ELDORIA_COMBAT_H

#include "common.h"
#include "enemies.h"

/*
 * Modulo Combat
 * Formula de dano, projeteis (bola de fogo, orbe sombrio, osso),
 * efeitos visuais (faiscas, fumaca), numeros flutuantes e a resolucao
 * de todos os acertos entre heroi e inimigos.
 */

struct World;

#define MAX_PROJECTILES 64
#define MAX_EFFECTS     48
#define MAX_FLOAT_TEXTS 32

typedef enum ProjectileKind {
    PROJ_FIREBALL = 0,
    PROJ_DARK_ORB,
    PROJ_BONE
} ProjectileKind;

typedef struct Projectile {
    bool           active;
    ProjectileKind kind;
    float          x, y, prev_x, prev_y;   /* centro */
    float          vx, vy;
    float          life;
    float          anim;
    int            damage;
    bool           hostile;                /* true = atinge o heroi */
} Projectile;

typedef enum EffectKind {
    EFFECT_SPARK = 0,
    EFFECT_SMOKE
} EffectKind;

typedef struct Effect {
    bool       active;
    EffectKind kind;
    float      x, y;
    float      time;
} Effect;

typedef struct FloatText {
    bool      active;
    float     x, y;
    float     time;
    char      text[24];
    SDL_Color color;
} FloatText;

typedef struct CombatState {
    Projectile projectiles[MAX_PROJECTILES];
    Effect     effects[MAX_EFFECTS];
    FloatText  texts[MAX_FLOAT_TEXTS];
} CombatState;

void combat_clear(CombatState *c);

/* ataque * variacao(85%..115%) - defesa/2, minimo 1; 10% de critico (x1.6) */
int combat_roll_damage(int atk, int def, bool *crit);

void combat_spawn_projectile(CombatState *c, ProjectileKind kind, float x, float y,
                             float vx, float vy, int damage, bool hostile);
void combat_spawn_effect(CombatState *c, EffectKind kind, float x, float y);
void combat_float_text(CombatState *c, float x, float y, SDL_Color color, const char *fmt, ...);

/* Golpes, projeteis, contato com inimigos, envelhecimento dos efeitos. */
void combat_update(struct World *world, float dt);

void combat_hit_enemy(struct World *world, Enemy *e, int damage, bool crit,
                      float from_x, float from_y);
void combat_hit_player(struct World *world, int atk, float from_x, float from_y);

void combat_render(const CombatState *c, int cam_x, int cam_y, float alpha);
void combat_render_texts(const CombatState *c, int cam_x, int cam_y);

#endif /* ELDORIA_COMBAT_H */

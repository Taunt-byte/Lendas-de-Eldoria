#ifndef ELDORIA_ENEMIES_H
#define ELDORIA_ENEMIES_H

#include "common.h"
#include "items.h"
#include "render.h"

/*
 * Modulo Enemies
 * Tabela de criaturas e a inteligencia artificial de cada uma:
 *  - AI_MELEE: vaga perto de casa, persegue, prepara e da um bote.
 *    Com 'ranged' tambem arremessa ossos a distancia.
 *  - AI_FLYER: voo ondulante e imprevisivel.
 *  - AI_BOSS : Rei Sombrio, com investidas, orbes em leque e 2 fases.
 */

struct World;

typedef enum EnemyType {
    ENEMY_NONE = -1,
    ENEMY_SLIME = 0,
    ENEMY_WOLF,
    ENEMY_BAT,
    ENEMY_SKELETON,
    ENEMY_GOBLIN,
    ENEMY_DARK_KING,
    ENEMY_TYPE_COUNT
} EnemyType;

typedef enum EnemyAI {
    AI_MELEE = 0,
    AI_FLYER,
    AI_BOSS
} EnemyAI;

typedef struct EnemyDef {
    const char *key;
    const char *name;
    TextureId   texture;
    int         sprite_row;
    int         frame_w, frame_h;
    int         frame_count;
    float       anim_fps;
    int         hit_w, hit_h;        /* caixa de colisao */
    int         hp, atk, def;
    float       speed, chase_speed;
    float       aggro_range;         /* pixels */
    float       attack_range;
    float       attack_cooldown;
    int         xp;
    int         gold_min, gold_max;
    ItemId      drop;
    int         drop_chance;         /* % */
    EnemyAI     ai;
    bool        ranged;
} EnemyDef;

typedef enum EnemyState {
    ENEMY_IDLE = 0,
    ENEMY_WANDER,
    ENEMY_CHASE,
    ENEMY_WINDUP,
    ENEMY_LUNGE,
    ENEMY_RECOVER,
    ENEMY_RETURN,
    ENEMY_SLEEP,      /* chefe antes de acordar */
    ENEMY_DEAD
} EnemyState;

typedef struct Enemy {
    bool       active;
    EnemyType  type;
    EnemyState state;
    float      x, y, prev_x, prev_y;
    float      home_x, home_y;
    float      vx, vy;
    float      knock_x, knock_y;
    int        hp, max_hp;
    float      state_timer;
    float      attack_timer;
    float      special_timer;
    float      flash_timer;
    float      anim_timer;
    int        anim_frame;
    bool       face_left;
    int        last_swing;       /* ultimo golpe do heroi que acertou */
    int        phase;            /* chefe */
} Enemy;

const EnemyDef *enemy_def(EnemyType type);
EnemyType enemy_type_from_key(const char *key);

void enemy_spawn(Enemy *e, EnemyType type, int tile_x, int tile_y);

float enemy_center_x(const Enemy *e);
float enemy_center_y(const Enemy *e);

/* Atualiza todos os inimigos ativos do World. */
void enemies_update(struct World *world, float dt);

void enemy_render(const Enemy *e, int cam_x, int cam_y, float alpha);

/* Barra de vida do chefe no topo da tela */
void enemy_render_boss_bar(const Enemy *e);

#endif /* ELDORIA_ENEMIES_H */

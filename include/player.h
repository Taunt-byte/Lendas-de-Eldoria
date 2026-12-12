#ifndef ELDORIA_PLAYER_H
#define ELDORIA_PLAYER_H

#include "animation.h"
#include "common.h"
#include "equipment.h"

/*
 * Modulo Player
 * Heroi controlado pelo jogador: movimento com colisao, estados
 * (parado, andando, atacando, conjurando, ferido, morto), atributos,
 * nivel/experiencia e desenho animado.
 *
 * Posicao (x, y) = canto superior esquerdo da caixa de colisao dos PES.
 * O sprite (16x24) e desenhado acima dela.
 */

#define PLAYER_HITBOX_W   10
#define PLAYER_HITBOX_H    8
#define PLAYER_SPRITE_W   16
#define PLAYER_SPRITE_H   24
#define SPELL_MP_COST      6

typedef enum PlayerState {
    PLAYER_IDLE = 0,
    PLAYER_WALK,
    PLAYER_ATTACK,
    PLAYER_CAST,
    PLAYER_HURT,
    PLAYER_DEAD
} PlayerState;

/* O que o player pediu neste tick (o World executa) */
typedef enum PlayerAction {
    PLAYER_ACTION_NONE = 0,
    PLAYER_ACTION_ATTACK,
    PLAYER_ACTION_CAST,
    PLAYER_ACTION_NO_MANA
} PlayerAction;

typedef struct Player {
    float x, y;
    float prev_x, prev_y;
    float knock_x, knock_y;
    Direction   dir;
    PlayerState state;
    Animator    anim;
    bool  moving;

    float state_timer;
    float attack_cooldown;
    float cast_cooldown;
    float invuln_timer;
    float regen_timer;
    int   swing_id;          /* muda a cada golpe: cada inimigo leva 1 hit por golpe */

    int level;
    int xp;
    int hp, mp;
    int gold;

    /* atributos base (sobem com o nivel) */
    int base_max_hp, base_max_mp, base_atk, base_def;
    /* atributos finais (base + equipamento) */
    int max_hp, max_mp, atk, def;
} Player;

void player_init(Player *p);
void player_place(Player *p, int tile_x, int tile_y, Direction dir);
void player_place_pixels(Player *p, float x, float y, Direction dir);

void player_recalc_stats(Player *p, const Equipment *eq);

PlayerAction player_update(Player *p, CollisionFn collide, void *ctx, float dt);

bool  player_attack_active(const Player *p);
void  player_attack_box(const Player *p, float *x, float *y, float *w, float *h);
float player_center_x(const Player *p);
float player_center_y(const Player *p);   /* centro do corpo, nao dos pes */

int  player_xp_to_next(const Player *p);
int  player_add_xp(Player *p, int amount);   /* retorna niveis ganhos */
void player_heal(Player *p, int hp, int mp);

bool player_can_be_hit(const Player *p);
/* Aplica dano ja calculado; retorna true se morreu. */
bool player_take_damage(Player *p, int damage, float from_x, float from_y);
void player_revive(Player *p);

void player_render(const Player *p, int cam_x, int cam_y, float alpha);

#endif /* ELDORIA_PLAYER_H */

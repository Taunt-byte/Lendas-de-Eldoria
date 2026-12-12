#include "player.h"

#include <math.h>

#include "audio.h"
#include "input.h"
#include "render.h"

#define WALK_SPEED        72.0f
#define RUN_SPEED        115.0f
#define ATTACK_DURATION    0.28f
#define ATTACK_COOLDOWN    0.36f
#define ATTACK_ACTIVE_FROM 0.05f
#define ATTACK_ACTIVE_TO   0.20f
#define CAST_DURATION      0.25f
#define CAST_COOLDOWN      0.55f
#define HURT_DURATION      0.22f
#define INVULN_TIME        1.0f
#define KNOCKBACK_SPEED  170.0f
#define MP_REGEN_INTERVAL  2.5f

/* Clips: linha = direcao (baixo, cima, esquerda, direita) */
static const AnimClip s_idle[DIR_COUNT] = {
    { 0, 0, 1, 0.0f, true }, { 1, 0, 1, 0.0f, true },
    { 2, 0, 1, 0.0f, true }, { 3, 0, 1, 0.0f, true },
};
static const AnimClip s_walk[DIR_COUNT] = {
    { 0, 0, 4, 8.0f, true }, { 1, 0, 4, 8.0f, true },
    { 2, 0, 4, 8.0f, true }, { 3, 0, 4, 8.0f, true },
};
static const AnimClip s_run[DIR_COUNT] = {
    { 0, 0, 4, 12.0f, true }, { 1, 0, 4, 12.0f, true },
    { 2, 0, 4, 12.0f, true }, { 3, 0, 4, 12.0f, true },
};
static const AnimClip s_attack[DIR_COUNT] = {
    { 0, 4, 1, 0.0f, false }, { 1, 4, 1, 0.0f, false },
    { 2, 4, 1, 0.0f, false }, { 3, 4, 1, 0.0f, false },
};

void player_init(Player *p)
{
    SDL_memset(p, 0, sizeof *p);
    p->dir = DIR_DOWN;
    p->state = PLAYER_IDLE;
    p->level = 1;
    p->base_max_hp = 60;
    p->base_max_mp = 20;
    p->base_atk = 6;
    p->base_def = 2;
    p->max_hp = p->base_max_hp;
    p->max_mp = p->base_max_mp;
    p->atk = p->base_atk;
    p->def = p->base_def;
    p->hp = p->max_hp;
    p->mp = p->max_mp;
    p->gold = 30;
    animator_restart(&p->anim, &s_idle[DIR_DOWN]);
}

void player_place_pixels(Player *p, float x, float y, Direction dir)
{
    p->x = p->prev_x = x;
    p->y = p->prev_y = y;
    p->dir = dir;
    p->knock_x = p->knock_y = 0.0f;
    if (p->state != PLAYER_DEAD) {
        p->state = PLAYER_IDLE;
    }
    animator_restart(&p->anim, &s_idle[dir]);
}

void player_place(Player *p, int tile_x, int tile_y, Direction dir)
{
    player_place_pixels(p,
                        (float)(tile_x * TILE_SIZE + (TILE_SIZE - PLAYER_HITBOX_W) / 2),
                        (float)(tile_y * TILE_SIZE + TILE_SIZE - PLAYER_HITBOX_H - 1),
                        dir);
}

void player_recalc_stats(Player *p, const Equipment *eq)
{
    StatBonus b = equipment_bonus(eq);
    p->max_hp = p->base_max_hp + b.max_hp;
    p->max_mp = p->base_max_mp + b.max_mp;
    p->atk = p->base_atk + b.atk;
    p->def = p->base_def + b.def;
    p->hp = clampi(p->hp, 0, p->max_hp);
    p->mp = clampi(p->mp, 0, p->max_mp);
}

/* Move em um eixo por vez: assim o heroi "desliza" pelas paredes. */
static void move_axis(Player *p, float dx, float dy, CollisionFn collide, void *ctx)
{
    if (dx != 0.0f) {
        float nx = p->x + dx;
        if (!collide(ctx, nx, p->y, PLAYER_HITBOX_W, PLAYER_HITBOX_H)) {
            p->x = nx;
        }
    }
    if (dy != 0.0f) {
        float ny = p->y + dy;
        if (!collide(ctx, p->x, ny, PLAYER_HITBOX_W, PLAYER_HITBOX_H)) {
            p->y = ny;
        }
    }
}

PlayerAction player_update(Player *p, CollisionFn collide, void *ctx, float dt)
{
    PlayerAction action = PLAYER_ACTION_NONE;
    p->prev_x = p->x;
    p->prev_y = p->y;

    if (p->state == PLAYER_DEAD) {
        return action;
    }

    p->state_timer -= dt;
    p->attack_cooldown -= dt;
    p->cast_cooldown -= dt;
    if (p->invuln_timer > 0.0f) p->invuln_timer -= dt;

    /* Regeneracao lenta de mana */
    p->regen_timer += dt;
    if (p->regen_timer >= MP_REGEN_INTERVAL) {
        p->regen_timer = 0.0f;
        if (p->mp < p->max_mp) p->mp++;
    }

    /* Empurrao ao levar dano */
    if (p->knock_x != 0.0f || p->knock_y != 0.0f) {
        move_axis(p, p->knock_x * dt, p->knock_y * dt, collide, ctx);
        p->knock_x *= 0.82f;
        p->knock_y *= 0.82f;
        if (fabsf(p->knock_x) < 5.0f) p->knock_x = 0.0f;
        if (fabsf(p->knock_y) < 5.0f) p->knock_y = 0.0f;
    }

    /* Estados que bloqueiam o controle */
    if (p->state == PLAYER_ATTACK || p->state == PLAYER_CAST || p->state == PLAYER_HURT) {
        if (p->state_timer > 0.0f) {
            animator_update(&p->anim, dt);
            return action;
        }
        p->state = PLAYER_IDLE;
    }

    /* Ataque e magia */
    if (input_pressed(ACTION_ATTACK) && p->attack_cooldown <= 0.0f) {
        p->state = PLAYER_ATTACK;
        p->state_timer = ATTACK_DURATION;
        p->attack_cooldown = ATTACK_COOLDOWN;
        p->swing_id++;
        animator_restart(&p->anim, &s_attack[p->dir]);
        audio_play_sfx(SFX_SWING);
        return PLAYER_ACTION_ATTACK;
    }
    if (input_pressed(ACTION_SKILL) && p->cast_cooldown <= 0.0f) {
        if (p->mp < SPELL_MP_COST) {
            return PLAYER_ACTION_NO_MANA;
        }
        p->mp -= SPELL_MP_COST;
        p->state = PLAYER_CAST;
        p->state_timer = CAST_DURATION;
        p->cast_cooldown = CAST_COOLDOWN;
        animator_restart(&p->anim, &s_attack[p->dir]);
        return PLAYER_ACTION_CAST;
    }

    /* Movimento */
    float mx = 0.0f, my = 0.0f;
    if (input_down(ACTION_LEFT))  mx -= 1.0f;
    if (input_down(ACTION_RIGHT)) mx += 1.0f;
    if (input_down(ACTION_UP))    my -= 1.0f;
    if (input_down(ACTION_DOWN))  my += 1.0f;

    p->moving = (mx != 0.0f || my != 0.0f);
    bool running = input_down(ACTION_RUN);

    if (p->moving) {
        /* Mantem a direcao atual se ela ainda faz parte do movimento */
        bool keep = (p->dir == DIR_LEFT && mx < 0) || (p->dir == DIR_RIGHT && mx > 0) ||
                    (p->dir == DIR_UP && my < 0) || (p->dir == DIR_DOWN && my > 0);
        if (!keep) {
            p->dir = mx != 0.0f ? (mx < 0 ? DIR_LEFT : DIR_RIGHT) : (my < 0 ? DIR_UP : DIR_DOWN);
        }
        if (mx != 0.0f && my != 0.0f) {
            mx *= 0.70710678f;
            my *= 0.70710678f;
        }
        float speed = running ? RUN_SPEED : WALK_SPEED;
        move_axis(p, mx * speed * dt, my * speed * dt, collide, ctx);
        p->state = PLAYER_WALK;
        animator_play(&p->anim, running ? &s_run[p->dir] : &s_walk[p->dir]);
    } else {
        p->state = PLAYER_IDLE;
        animator_play(&p->anim, &s_idle[p->dir]);
    }
    animator_update(&p->anim, dt);
    return action;
}

bool player_attack_active(const Player *p)
{
    if (p->state != PLAYER_ATTACK) return false;
    float elapsed = ATTACK_DURATION - p->state_timer;
    return elapsed >= ATTACK_ACTIVE_FROM && elapsed <= ATTACK_ACTIVE_TO;
}

void player_attack_box(const Player *p, float *x, float *y, float *w, float *h)
{
    float cx = p->x + PLAYER_HITBOX_W / 2.0f;
    float cy = p->y + PLAYER_HITBOX_H / 2.0f;
    switch (p->dir) {
    case DIR_RIGHT: *x = cx + 2;  *y = cy - 16; *w = 18; *h = 20; break;
    case DIR_LEFT:  *x = cx - 20; *y = cy - 16; *w = 18; *h = 20; break;
    case DIR_UP:    *x = cx - 10; *y = cy - 30; *w = 20; *h = 18; break;
    default:        *x = cx - 10; *y = cy - 2;  *w = 20; *h = 18; break;
    }
}

float player_center_x(const Player *p)
{
    return p->x + PLAYER_HITBOX_W / 2.0f;
}

float player_center_y(const Player *p)
{
    return p->y - 6.0f;
}

int player_xp_to_next(const Player *p)
{
    return 30 + p->level * p->level * 20;
}

int player_add_xp(Player *p, int amount)
{
    int gained = 0;
    p->xp += amount;
    while (p->xp >= player_xp_to_next(p) && p->level < 99) {
        p->xp -= player_xp_to_next(p);
        p->level++;
        p->base_max_hp += 10;
        p->base_max_mp += 4;
        p->base_atk += 2;
        p->base_def += 1;
        gained++;
    }
    return gained;
}

void player_heal(Player *p, int hp, int mp)
{
    p->hp = clampi(p->hp + hp, 0, p->max_hp);
    p->mp = clampi(p->mp + mp, 0, p->max_mp);
}

bool player_can_be_hit(const Player *p)
{
    return p->state != PLAYER_DEAD && p->invuln_timer <= 0.0f;
}

bool player_take_damage(Player *p, int damage, float from_x, float from_y)
{
    if (!player_can_be_hit(p)) {
        return false;
    }
    p->hp -= damage;
    p->invuln_timer = INVULN_TIME;

    float dx = player_center_x(p) - from_x;
    float dy = (p->y + PLAYER_HITBOX_H / 2.0f) - from_y;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.001f) { dx = 0.0f; dy = 1.0f; len = 1.0f; }
    p->knock_x = dx / len * KNOCKBACK_SPEED;
    p->knock_y = dy / len * KNOCKBACK_SPEED;

    if (p->hp <= 0) {
        p->hp = 0;
        p->state = PLAYER_DEAD;
        return true;
    }
    p->state = PLAYER_HURT;
    p->state_timer = HURT_DURATION;
    audio_play_sfx(SFX_HURT);
    return false;
}

void player_revive(Player *p)
{
    p->state = PLAYER_IDLE;
    p->hp = p->max_hp;
    p->mp = p->max_mp;
    p->invuln_timer = INVULN_TIME;
    p->knock_x = p->knock_y = 0.0f;
}

void player_render(const Player *p, int cam_x, int cam_y, float alpha)
{
    float x = lerpf(p->prev_x, p->x, alpha);
    float y = lerpf(p->prev_y, p->y, alpha);
    int dx = (int)floorf(x) - (PLAYER_SPRITE_W - PLAYER_HITBOX_W) / 2 - cam_x;
    int dy = (int)floorf(y) + PLAYER_HITBOX_H - PLAYER_SPRITE_H - cam_y;

    /* sombra */
    render_sprite(TEX_EFFECTS, 8 * 16, 16, 16, 16, dx, dy + PLAYER_SPRITE_H - 10, SDL_FLIP_NONE);

    /* pisca enquanto invulneravel */
    if (p->invuln_timer > 0.0f && ((int)(p->invuln_timer * 20.0f) % 2) == 0 && p->state != PLAYER_DEAD) {
        return;
    }

    SDL_Color mod = COLOR_WHITE_MOD;
    double angle = 0.0;
    if (p->state == PLAYER_HURT) {
        mod = (SDL_Color){ 255, 120, 120, 255 };
    } else if (p->state == PLAYER_DEAD) {
        mod = (SDL_Color){ 160, 160, 180, 255 };
        angle = 90.0;
    } else if (p->state == PLAYER_CAST) {
        mod = (SDL_Color){ 255, 200, 140, 255 };
    }

    int col = animator_column(&p->anim);
    int row = animator_row(&p->anim);
    render_sprite_ex(TEX_HERO, col * PLAYER_SPRITE_W, row * PLAYER_SPRITE_H,
                     PLAYER_SPRITE_W, PLAYER_SPRITE_H, dx, dy,
                     PLAYER_SPRITE_W, PLAYER_SPRITE_H, angle, SDL_FLIP_NONE, mod);

    /* arco do golpe */
    if (p->state == PLAYER_ATTACK) {
        float elapsed = ATTACK_DURATION - p->state_timer;
        int frame = clampi((int)(elapsed / ATTACK_DURATION * 3.0f), 0, 2);
        float bx, by, bw, bh;
        player_attack_box(p, &bx, &by, &bw, &bh);
        static const double angles[DIR_COUNT] = { 90.0, -90.0, 180.0, 0.0 };
        int size = 20;
        int sx = (int)(bx + bw / 2.0f) - size / 2 - cam_x;
        int sy = (int)(by + bh / 2.0f) - size / 2 - cam_y;
        render_sprite_ex(TEX_EFFECTS, frame * 16, 0, 16, 16, sx, sy, size, size,
                         angles[p->dir], SDL_FLIP_NONE, COLOR_WHITE_MOD);
    }
}

#include "enemies.h"

#include <math.h>
#include <string.h>

#include "audio.h"
#include "combat.h"
#include "text.h"
#include "world.h"

#define HOME_LEASH        170.0f   /* distancia maxima de casa antes de desistir */
#define WANDER_RADIUS      48.0f
#define WINDUP_TIME         0.35f
#define LUNGE_TIME          0.20f
#define RECOVER_TIME        0.45f
#define LUNGE_MULTIPLIER    3.0f
#define BONE_SPEED        120.0f
#define ORB_SPEED          85.0f

/*      chave          nome           textura     lin  fw  fh  qd  fps  hw  hh   hp  atk def  vel  persg aggro alc  recarga xp  ouro      drop            %   IA        dist */
static const EnemyDef s_enemies[ENEMY_TYPE_COUNT] = {
    [ENEMY_SLIME]     = { "slime",       "Gosma",       TEX_ENEMIES, 0, 16, 16, 4,  6.0f, 12,  8,  18,  6, 0, 22.0f, 38.0f,  80.0f, 26.0f, 1.6f,  8,   1,   4, ITEM_SLIME_GEL, 40, AI_MELEE, false },
    [ENEMY_WOLF]      = { "lobo",        "Lobo",        TEX_ENEMIES, 1, 16, 16, 4, 10.0f, 12,  8,  34, 10, 2, 30.0f, 70.0f, 110.0f, 34.0f, 1.4f, 16,   3,   8, ITEM_WOLF_PELT, 60, AI_MELEE, false },
    [ENEMY_BAT]       = { "morcego",     "Morcego",     TEX_ENEMIES, 2, 16, 16, 4, 12.0f, 10,  8,  22, 11, 1, 40.0f, 60.0f, 100.0f, 20.0f, 1.2f, 14,   2,   6, ITEM_BAT_WING,  45, AI_FLYER, false },
    [ENEMY_SKELETON]  = { "esqueleto",   "Esqueleto",   TEX_ENEMIES, 3, 16, 16, 4,  7.0f, 10,  8,  56, 15, 5, 24.0f, 46.0f, 120.0f, 30.0f, 1.5f, 28,   5,  12, ITEM_BONE,      50, AI_MELEE, true  },
    [ENEMY_GOBLIN]    = { "goblin",      "Goblin",      TEX_ENEMIES, 4, 16, 16, 4,  8.0f, 10,  8,  44, 13, 3, 28.0f, 58.0f, 100.0f, 28.0f, 1.3f, 22,   6,  14, ITEM_POTION,    20, AI_MELEE, false },
    [ENEMY_DARK_KING] = { "rei_sombrio", "Rei Sombrio", TEX_BOSS,    0, 32, 32, 4,  4.0f, 20, 12, 650, 26, 9, 30.0f, 48.0f, 150.0f, 40.0f, 2.0f, 400, 200, 200, ITEM_NONE,       0, AI_BOSS,  false },
};

const EnemyDef *enemy_def(EnemyType type)
{
    if ((int)type < 0 || type >= ENEMY_TYPE_COUNT) {
        return &s_enemies[0];
    }
    return &s_enemies[type];
}

EnemyType enemy_type_from_key(const char *key)
{
    for (int i = 0; i < ENEMY_TYPE_COUNT; i++) {
        if (strcmp(s_enemies[i].key, key) == 0) {
            return (EnemyType)i;
        }
    }
    return ENEMY_NONE;
}

void enemy_spawn(Enemy *e, EnemyType type, int tile_x, int tile_y)
{
    const EnemyDef *def = enemy_def(type);
    SDL_memset(e, 0, sizeof *e);
    e->active = true;
    e->type = type;
    e->x = e->prev_x = e->home_x = (float)(tile_x * TILE_SIZE + (TILE_SIZE - def->hit_w) / 2);
    e->y = e->prev_y = e->home_y = (float)(tile_y * TILE_SIZE + TILE_SIZE - def->hit_h - 1);
    e->hp = e->max_hp = def->hp;
    e->state = def->ai == AI_BOSS ? ENEMY_SLEEP : ENEMY_IDLE;
    e->state_timer = rand_float(0.2f, 1.5f);
    e->special_timer = 2.0f;
    e->anim_frame = rand_int(0, def->frame_count - 1);
    e->last_swing = -1;
}

float enemy_center_x(const Enemy *e)
{
    return e->x + enemy_def(e->type)->hit_w / 2.0f;
}

float enemy_center_y(const Enemy *e)
{
    return e->y + enemy_def(e->type)->hit_h / 2.0f;
}

/* ------------------------------------------------------------------ */
/* Movimento                                                           */
/* ------------------------------------------------------------------ */

/* Retorna true se bateu em algo. */
static bool enemy_move(World *w, Enemy *e, float dx, float dy)
{
    const EnemyDef *def = enemy_def(e->type);
    bool blocked = false;
    if (dx != 0.0f) {
        if (!world_collides_enemy(w, e->x + dx, e->y, (float)def->hit_w, (float)def->hit_h)) {
            e->x += dx;
        } else {
            blocked = true;
        }
    }
    if (dy != 0.0f) {
        if (!world_collides_enemy(w, e->x, e->y + dy, (float)def->hit_w, (float)def->hit_h)) {
            e->y += dy;
        } else {
            blocked = true;
        }
    }
    if (dx < -0.01f) e->face_left = true;
    else if (dx > 0.01f) e->face_left = false;
    return blocked;
}

static bool move_towards(World *w, Enemy *e, float tx, float ty, float speed, float dt)
{
    float dx = tx - enemy_center_x(e);
    float dy = ty - enemy_center_y(e);
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.0f) return false;
    return enemy_move(w, e, dx / len * speed * dt, dy / len * speed * dt);
}

static float distance_to(const Enemy *e, float x, float y)
{
    float dx = x - enemy_center_x(e);
    float dy = y - enemy_center_y(e);
    return sqrtf(dx * dx + dy * dy);
}

static void aim_velocity(Enemy *e, float tx, float ty, float speed)
{
    float dx = tx - enemy_center_x(e);
    float dy = ty - enemy_center_y(e);
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.01f) len = 1.0f;
    e->vx = dx / len * speed;
    e->vy = dy / len * speed;
}

/* ------------------------------------------------------------------ */
/* IA corpo a corpo                                                    */
/* ------------------------------------------------------------------ */

static void ai_melee(World *w, Enemy *e, const EnemyDef *def, float px, float py, bool player_ok, float dt)
{
    float dist = distance_to(e, px, py);
    float home_dist = distance_to(e, e->home_x, e->home_y);
    bool sees_player = player_ok && dist < def->aggro_range;

    switch (e->state) {
    case ENEMY_IDLE:
        e->state_timer -= dt;
        if (sees_player) {
            e->state = ENEMY_CHASE;
        } else if (e->state_timer <= 0.0f) {
            Direction d = home_dist > WANDER_RADIUS
                              ? dir_from_vector(e->home_x - e->x, e->home_y - e->y)
                              : (Direction)rand_int(0, DIR_COUNT - 1);
            e->vx = dir_dx(d) * def->speed;
            e->vy = dir_dy(d) * def->speed;
            e->state = ENEMY_WANDER;
            e->state_timer = rand_float(0.8f, 1.8f);
        }
        break;

    case ENEMY_WANDER:
        e->state_timer -= dt;
        if (sees_player) {
            e->state = ENEMY_CHASE;
        } else if (enemy_move(w, e, e->vx * dt, e->vy * dt) || e->state_timer <= 0.0f) {
            e->state = ENEMY_IDLE;
            e->state_timer = rand_float(1.0f, 2.5f);
        }
        break;

    case ENEMY_CHASE:
        if (!player_ok || dist > def->aggro_range * 1.8f || home_dist > HOME_LEASH) {
            e->state = ENEMY_RETURN;
            break;
        }
        if (dist < def->attack_range && e->attack_timer <= 0.0f) {
            e->state = ENEMY_WINDUP;
            e->state_timer = WINDUP_TIME;
            aim_velocity(e, px, py, def->chase_speed * LUNGE_MULTIPLIER);
            break;
        }
        if (def->ranged && e->special_timer <= 0.0f && dist > 48.0f) {
            float vx, vy;
            float dx = px - enemy_center_x(e), dy = py - enemy_center_y(e);
            vx = dx / dist * BONE_SPEED;
            vy = dy / dist * BONE_SPEED;
            combat_spawn_projectile(&w->combat, PROJ_BONE, enemy_center_x(e), enemy_center_y(e) - 4,
                                    vx, vy, def->atk, true);
            e->special_timer = rand_float(2.2f, 3.2f);
        }
        if (dist > def->attack_range * 0.6f) {
            move_towards(w, e, px, py, def->chase_speed, dt);
        }
        break;

    case ENEMY_WINDUP:
        e->state_timer -= dt;
        if (e->state_timer <= 0.0f) {
            e->state = ENEMY_LUNGE;
            e->state_timer = LUNGE_TIME;
        }
        break;

    case ENEMY_LUNGE:
        e->state_timer -= dt;
        enemy_move(w, e, e->vx * dt, e->vy * dt);
        if (e->state_timer <= 0.0f) {
            e->state = ENEMY_RECOVER;
            e->state_timer = RECOVER_TIME;
            e->attack_timer = def->attack_cooldown;
        }
        break;

    case ENEMY_RECOVER:
        e->state_timer -= dt;
        if (e->state_timer <= 0.0f) {
            e->state = ENEMY_CHASE;
        }
        break;

    case ENEMY_RETURN:
        if (sees_player && home_dist < HOME_LEASH * 0.6f) {
            e->state = ENEMY_CHASE;
        } else if (home_dist < 4.0f || move_towards(w, e, e->home_x + def->hit_w / 2.0f,
                                                     e->home_y + def->hit_h / 2.0f, def->speed * 1.5f, dt)) {
            e->state = ENEMY_IDLE;
            e->state_timer = rand_float(0.5f, 1.5f);
            if (e->hp < e->max_hp) e->hp = SDL_min(e->max_hp, e->hp + e->max_hp / 4);
        }
        break;

    default:
        e->state = ENEMY_IDLE;
        break;
    }
}

/* ------------------------------------------------------------------ */
/* IA voadora                                                          */
/* ------------------------------------------------------------------ */

static void ai_flyer(World *w, Enemy *e, const EnemyDef *def, float px, float py, bool player_ok, float dt)
{
    float dist = distance_to(e, px, py);
    float t = w->time + (float)(e - w->enemies) * 1.7f;   /* fase diferente para cada morcego */

    if (player_ok && dist < def->aggro_range && distance_to(e, e->home_x, e->home_y) < HOME_LEASH) {
        e->state = ENEMY_CHASE;
        float angle = atan2f(py - enemy_center_y(e), px - enemy_center_x(e));
        angle += sinf(t * 5.0f) * 0.9f;   /* zigue-zague */
        float speed = def->chase_speed * (0.8f + 0.4f * sinf(t * 2.3f));
        enemy_move(w, e, cosf(angle) * speed * dt, sinf(angle) * speed * dt);
    } else {
        e->state = ENEMY_WANDER;
        float tx = e->home_x + cosf(t * 0.9f) * 24.0f;
        float ty = e->home_y + sinf(t * 1.3f) * 16.0f;
        move_towards(w, e, tx, ty, def->speed, dt);
    }
}

/* ------------------------------------------------------------------ */
/* Chefe: Rei Sombrio                                                  */
/* ------------------------------------------------------------------ */

static void boss_shoot_ring(World *w, Enemy *e, int count, float offset, int damage)
{
    for (int i = 0; i < count; i++) {
        float a = offset + (float)i / (float)count * 6.2831853f;
        combat_spawn_projectile(&w->combat, PROJ_DARK_ORB, enemy_center_x(e), enemy_center_y(e) - 10,
                                cosf(a) * ORB_SPEED, sinf(a) * ORB_SPEED, damage, true);
    }
}

static void ai_boss(World *w, Enemy *e, const EnemyDef *def, float px, float py, bool player_ok, float dt)
{
    float dist = distance_to(e, px, py);

    if (e->state == ENEMY_SLEEP) {
        if (player_ok && dist < def->aggro_range) {
            e->state = ENEMY_CHASE;
            e->attack_timer = 2.0f;
            e->special_timer = 1.5f;
            w->boss_awake = true;
            audio_play_sfx(SFX_BOSS_ROAR);
            camera_shake(&w->camera, 3.0f, 0.8f);
            world_toast(w, COLOR_PURPLE, "O Rei Sombrio despertou!");
        }
        return;
    }

    /* Fase 2 abaixo de metade da vida */
    if (e->phase == 0 && e->hp < e->max_hp / 2) {
        e->phase = 1;
        audio_play_sfx(SFX_BOSS_ROAR);
        camera_shake(&w->camera, 4.0f, 1.0f);
        world_toast(w, COLOR_RED, "O Rei Sombrio entra em fúria!");
        boss_shoot_ring(w, e, 16, 0.0f, def->atk);
    }

    if (!player_ok) {
        return;
    }

    /* Leque de orbes */
    if (e->special_timer <= 0.0f && e->state != ENEMY_LUNGE) {
        int count = e->phase ? 12 : 8;
        boss_shoot_ring(w, e, count, w->time * 1.7f, def->atk * 3 / 4);
        e->special_timer = e->phase ? 2.3f : 3.4f;
        audio_play_sfx(SFX_FIREBALL);
    }

    float speed = e->phase ? def->chase_speed : def->speed;
    switch (e->state) {
    case ENEMY_CHASE:
        if (e->attack_timer <= 0.0f && dist < def->attack_range * 4.0f) {
            e->state = ENEMY_WINDUP;
            e->state_timer = e->phase ? 0.45f : 0.65f;
        } else if (dist > 20.0f) {
            move_towards(w, e, px, py, speed, dt);
        }
        break;
    case ENEMY_WINDUP:
        e->state_timer -= dt;
        if (e->state_timer <= 0.0f) {
            aim_velocity(e, px, py, e->phase ? 260.0f : 210.0f);
            e->state = ENEMY_LUNGE;
            e->state_timer = 0.45f;
        }
        break;
    case ENEMY_LUNGE:
        e->state_timer -= dt;
        if (enemy_move(w, e, e->vx * dt, e->vy * dt)) {
            camera_shake(&w->camera, 2.5f, 0.25f);
            e->state_timer = 0.0f;
        }
        if (e->state_timer <= 0.0f) {
            e->state = ENEMY_RECOVER;
            e->state_timer = e->phase ? 0.4f : 0.7f;
            e->attack_timer = def->attack_cooldown * (e->phase ? 0.7f : 1.0f);
        }
        break;
    case ENEMY_RECOVER:
        e->state_timer -= dt;
        if (e->state_timer <= 0.0f) e->state = ENEMY_CHASE;
        break;
    default:
        e->state = ENEMY_CHASE;
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Atualizacao geral                                                   */
/* ------------------------------------------------------------------ */

void enemies_update(World *w, float dt)
{
    Player *p = &w->player;
    float px = player_center_x(p);
    float py = p->y + PLAYER_HITBOX_H / 2.0f;
    bool player_ok = p->state != PLAYER_DEAD && !w->transitioning;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        const EnemyDef *def = enemy_def(e->type);

        e->prev_x = e->x;
        e->prev_y = e->y;

        if (e->state == ENEMY_DEAD) {
            e->state_timer -= dt;
            if (e->state_timer <= 0.0f) e->active = false;
            continue;
        }

        e->attack_timer -= dt;
        e->special_timer -= dt;
        if (e->flash_timer > 0.0f) e->flash_timer -= dt;

        /* empurrao de golpes recebidos */
        if (e->knock_x != 0.0f || e->knock_y != 0.0f) {
            enemy_move(w, e, e->knock_x * dt, e->knock_y * dt);
            e->knock_x *= 0.8f;
            e->knock_y *= 0.8f;
            if (fabsf(e->knock_x) < 4.0f) e->knock_x = 0.0f;
            if (fabsf(e->knock_y) < 4.0f) e->knock_y = 0.0f;
        }

        /* animacao */
        float fps = def->anim_fps * (e->state == ENEMY_CHASE || e->state == ENEMY_LUNGE ? 1.6f : 1.0f);
        if (e->state != ENEMY_SLEEP) {
            e->anim_timer += dt;
            if (e->anim_timer >= 1.0f / fps) {
                e->anim_timer = 0.0f;
                e->anim_frame = (e->anim_frame + 1) % def->frame_count;
            }
        }

        switch (def->ai) {
        case AI_MELEE: ai_melee(w, e, def, px, py, player_ok, dt); break;
        case AI_FLYER: ai_flyer(w, e, def, px, py, player_ok, dt); break;
        case AI_BOSS:  ai_boss(w, e, def, px, py, player_ok, dt);  break;
        }

        /* dano por contato */
        if (player_ok && e->state != ENEMY_SLEEP && player_can_be_hit(p) &&
            rects_overlap(e->x, e->y, (float)def->hit_w, (float)def->hit_h,
                          p->x, p->y, PLAYER_HITBOX_W, PLAYER_HITBOX_H)) {
            int atk = e->state == ENEMY_LUNGE ? def->atk : def->atk * 3 / 4;
            combat_hit_player(w, atk, enemy_center_x(e), enemy_center_y(e));
        }
    }
}

/* ------------------------------------------------------------------ */
/* Desenho                                                             */
/* ------------------------------------------------------------------ */

void enemy_render(const Enemy *e, int cam_x, int cam_y, float alpha)
{
    const EnemyDef *def = enemy_def(e->type);
    float x = lerpf(e->prev_x, e->x, alpha);
    float y = lerpf(e->prev_y, e->y, alpha);
    int dx = (int)floorf(x) + def->hit_w / 2 - def->frame_w / 2 - cam_x;
    int dy = (int)floorf(y) + def->hit_h - def->frame_h + 1 - cam_y;

    bool flying = def->ai == AI_FLYER;
    int shadow_y = dy + def->frame_h - 9;
    if (flying) {
        dy -= 8 + (e->anim_frame % 2);
    }

    /* sombra */
    if (def->frame_w > 16) {
        render_sprite_ex(TEX_EFFECTS, 8 * 16, 16, 16, 16, dx, shadow_y - 2, def->frame_w, 16,
                         0.0, SDL_FLIP_NONE, COLOR_WHITE_MOD);
    } else {
        render_sprite(TEX_EFFECTS, 8 * 16, 16, 16, 16, dx, shadow_y, SDL_FLIP_NONE);
    }

    SDL_Color mod = COLOR_WHITE_MOD;
    int shake = 0;
    if (e->state == ENEMY_DEAD) {
        mod.a = (Uint8)clampi((int)(e->state_timer / 0.35f * 255.0f), 0, 255);
    } else if (e->flash_timer > 0.0f) {
        mod = (SDL_Color){ 255, 110, 110, 255 };
    } else if (e->state == ENEMY_WINDUP) {
        mod = (SDL_Color){ 255, 220, 140, 255 };
        shake = ((SDL_GetTicks() / 40) % 2) ? 1 : -1;
    } else if (e->state == ENEMY_SLEEP) {
        mod = (SDL_Color){ 140, 120, 170, 255 };
    }

    render_sprite_ex(def->texture, e->anim_frame * def->frame_w, def->sprite_row * def->frame_h,
                     def->frame_w, def->frame_h, dx + shake, dy, def->frame_w, def->frame_h, 0.0,
                     e->face_left ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE, mod);

    /* barrinha de vida para inimigos comuns feridos */
    if (def->ai != AI_BOSS && e->hp < e->max_hp && e->state != ENEMY_DEAD) {
        int bw = 14;
        int bx = dx + def->frame_w / 2 - bw / 2;
        render_fill(bx, dy - 4, bw, 3, COLOR_DARK);
        render_fill(bx + 1, dy - 3, (bw - 2) * e->hp / e->max_hp, 1, COLOR_RED);
    }
}

void enemy_render_boss_bar(const Enemy *e)
{
    const EnemyDef *def = enemy_def(e->type);
    int w = 240;
    int x = (VIRTUAL_WIDTH - w) / 2;
    int y = VIRTUAL_HEIGHT - 16;   /* rodape: nao cobre o HUD nem as missoes */
    text_draw_shadow(FONT_BOLD, def->name, VIRTUAL_WIDTH / 2, y - 11, COLOR_PURPLE, ALIGN_CENTER);
    render_bar(x, y, w, 7, e->hp, e->max_hp, e->phase ? COLOR_RED : COLOR_PURPLE);
}

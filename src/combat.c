#include "combat.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>

#include "audio.h"
#include "render.h"
#include "text.h"
#include "world.h"

#define PROJECTILE_LIFE   2.5f
#define PROJECTILE_RADIUS 4.0f
#define EFFECT_DURATION   0.35f
#define TEXT_DURATION     0.9f
#define CRIT_CHANCE       10
#define CRIT_MULTIPLIER   1.6f
#define ENEMY_KNOCKBACK 150.0f

void combat_clear(CombatState *c)
{
    SDL_memset(c, 0, sizeof *c);
}

int combat_roll_damage(int atk, int def, bool *crit)
{
    float variance = rand_float(0.85f, 1.15f);
    float dmg = (float)atk * variance - (float)def * 0.5f;
    bool is_crit = rand_int(1, 100) <= CRIT_CHANCE;
    if (is_crit) {
        dmg *= CRIT_MULTIPLIER;
    }
    if (crit != NULL) {
        *crit = is_crit;
    }
    return dmg < 1.0f ? 1 : (int)(dmg + 0.5f);
}

void combat_spawn_projectile(CombatState *c, ProjectileKind kind, float x, float y,
                             float vx, float vy, int damage, bool hostile)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *p = &c->projectiles[i];
        if (!p->active) {
            p->active = true;
            p->kind = kind;
            p->x = p->prev_x = x;
            p->y = p->prev_y = y;
            p->vx = vx;
            p->vy = vy;
            p->life = PROJECTILE_LIFE;
            p->anim = 0.0f;
            p->damage = damage;
            p->hostile = hostile;
            return;
        }
    }
}

void combat_spawn_effect(CombatState *c, EffectKind kind, float x, float y)
{
    for (int i = 0; i < MAX_EFFECTS; i++) {
        Effect *e = &c->effects[i];
        if (!e->active) {
            e->active = true;
            e->kind = kind;
            e->x = x;
            e->y = y;
            e->time = 0.0f;
            return;
        }
    }
}

void combat_float_text(CombatState *c, float x, float y, SDL_Color color, const char *fmt, ...)
{
    int slot = 0;
    float oldest = -1.0f;
    for (int i = 0; i < MAX_FLOAT_TEXTS; i++) {
        if (!c->texts[i].active) { slot = i; break; }
        if (c->texts[i].time > oldest) { oldest = c->texts[i].time; slot = i; }
    }
    FloatText *t = &c->texts[slot];
    va_list args;
    va_start(args, fmt);
    vsnprintf(t->text, sizeof t->text, fmt, args);
    va_end(args);
    t->active = true;
    t->x = x + rand_float(-3.0f, 3.0f);
    t->y = y;
    t->time = 0.0f;
    t->color = color;
}

/* ------------------------------------------------------------------ */
/* Acertos                                                             */
/* ------------------------------------------------------------------ */

void combat_hit_enemy(World *w, Enemy *e, int damage, bool crit, float from_x, float from_y)
{
    if (!e->active || e->state == ENEMY_DEAD || e->state == ENEMY_SLEEP) {
        return;
    }
    const EnemyDef *def = enemy_def(e->type);
    e->hp -= damage;
    e->flash_timer = 0.15f;

    float cx = enemy_center_x(e), cy = enemy_center_y(e);
    combat_spawn_effect(&w->combat, EFFECT_SPARK, cx, cy - 4);
    combat_float_text(&w->combat, cx, cy - def->frame_h + 4, crit ? COLOR_GOLD : COLOR_WHITE,
                      crit ? "%d!" : "%d", damage);
    audio_play_sfx(SFX_HIT);

    if (def->ai != AI_BOSS) {
        float dx = cx - from_x, dy = cy - from_y;
        float len = sqrtf(dx * dx + dy * dy);
        if (len > 0.01f) {
            e->knock_x = dx / len * ENEMY_KNOCKBACK;
            e->knock_y = dy / len * ENEMY_KNOCKBACK;
        }
        /* levar dano interrompe o bote e faz perseguir */
        if (e->state == ENEMY_WINDUP || e->state == ENEMY_IDLE || e->state == ENEMY_WANDER ||
            e->state == ENEMY_RETURN) {
            e->state = ENEMY_CHASE;
        }
    }
    if (crit) {
        camera_shake(&w->camera, 1.5f, 0.12f);
    }

    if (e->hp <= 0) {
        e->hp = 0;
        e->state = ENEMY_DEAD;
        e->state_timer = 0.35f;
        combat_spawn_effect(&w->combat, EFFECT_SMOKE, cx, cy - 4);
        audio_play_sfx(SFX_ENEMY_DIE);
        world_on_enemy_killed(w, e);
    }
}

void combat_hit_player(World *w, int atk, float from_x, float from_y)
{
    Player *p = &w->player;
    if (!player_can_be_hit(p)) {
        return;
    }
    int damage = combat_roll_damage(atk, p->def, NULL);
    combat_float_text(&w->combat, player_center_x(p), p->y - 22, COLOR_RED, "-%d", damage);
    camera_shake(&w->camera, 2.0f, 0.18f);
    if (player_take_damage(p, damage, from_x, from_y)) {
        audio_play_sfx(SFX_ENEMY_DIE);
        w->death_timer = 2.2f;
    }
}

static void resolve_melee(World *w)
{
    Player *p = &w->player;
    if (!player_attack_active(p)) {
        return;
    }
    float ax, ay, aw, ah;
    player_attack_box(p, &ax, &ay, &aw, &ah);

    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->active || e->state == ENEMY_DEAD || e->last_swing == p->swing_id) {
            continue;
        }
        const EnemyDef *def = enemy_def(e->type);
        /* acerta o corpo inteiro (sprite), nao so os pes */
        float bx = e->x, by = e->y + def->hit_h - def->frame_h * 0.8f;
        float bw = (float)def->hit_w, bh = def->frame_h * 0.8f;
        if (rects_overlap(ax, ay, aw, ah, bx, by, bw, bh)) {
            e->last_swing = p->swing_id;
            bool crit;
            int dmg = combat_roll_damage(p->atk, def->def, &crit);
            combat_hit_enemy(w, e, dmg, crit, player_center_x(p), p->y);
        }
    }
}

static void update_projectiles(World *w, float dt)
{
    Player *p = &w->player;
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *pr = &w->combat.projectiles[i];
        if (!pr->active) continue;

        pr->prev_x = pr->x;
        pr->prev_y = pr->y;
        pr->x += pr->vx * dt;
        pr->y += pr->vy * dt;
        pr->life -= dt;
        pr->anim += dt;

        /* paredes (o "chao" do projetil fica uns pixels abaixo do centro) */
        if (pr->life <= 0.0f || map_area_solid(&w->map, pr->x - 2, pr->y + 4, 4, 4)) {
            if (pr->life > 0.0f) combat_spawn_effect(&w->combat, EFFECT_SPARK, pr->x, pr->y);
            pr->active = false;
            continue;
        }

        if (pr->hostile) {
            if (player_can_be_hit(p) &&
                rects_overlap(pr->x - PROJECTILE_RADIUS, pr->y - PROJECTILE_RADIUS,
                              PROJECTILE_RADIUS * 2, PROJECTILE_RADIUS * 2,
                              p->x, p->y - 14, PLAYER_HITBOX_W, PLAYER_HITBOX_H + 14)) {
                combat_hit_player(w, pr->damage, pr->x - pr->vx, pr->y - pr->vy);
                pr->active = false;
            }
            continue;
        }

        for (int j = 0; j < MAX_ENEMIES; j++) {
            Enemy *e = &w->enemies[j];
            if (!e->active || e->state == ENEMY_DEAD) continue;
            const EnemyDef *def = enemy_def(e->type);
            float by = e->y + def->hit_h - def->frame_h * 0.8f;
            if (rects_overlap(pr->x - PROJECTILE_RADIUS, pr->y - PROJECTILE_RADIUS,
                              PROJECTILE_RADIUS * 2, PROJECTILE_RADIUS * 2,
                              e->x, by, (float)def->hit_w, def->frame_h * 0.8f)) {
                bool crit;
                int dmg = combat_roll_damage(pr->damage, def->def, &crit);
                combat_hit_enemy(w, e, dmg, crit, pr->x - pr->vx, pr->y - pr->vy);
                audio_play_sfx(SFX_MAGIC_HIT);
                pr->active = false;
                break;
            }
        }
    }
}

void combat_update(World *w, float dt)
{
    resolve_melee(w);
    update_projectiles(w, dt);

    for (int i = 0; i < MAX_EFFECTS; i++) {
        Effect *e = &w->combat.effects[i];
        if (!e->active) continue;
        e->time += dt;
        if (e->time >= EFFECT_DURATION) e->active = false;
    }
    for (int i = 0; i < MAX_FLOAT_TEXTS; i++) {
        FloatText *t = &w->combat.texts[i];
        if (!t->active) continue;
        t->time += dt;
        t->y -= 22.0f * dt;
        if (t->time >= TEXT_DURATION) t->active = false;
    }
}

/* ------------------------------------------------------------------ */
/* Desenho                                                             */
/* ------------------------------------------------------------------ */

void combat_render(const CombatState *c, int cam_x, int cam_y, float alpha)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &c->projectiles[i];
        if (!p->active) continue;
        float x = lerpf(p->prev_x, p->x, alpha);
        float y = lerpf(p->prev_y, p->y, alpha);
        int frame = ((int)(p->anim * 10.0f)) % 2;
        int col;
        double angle = atan2(p->vy, p->vx) * 57.29577951;
        switch (p->kind) {
        case PROJ_FIREBALL: col = 3 + frame; break;
        case PROJ_DARK_ORB: col = 5 + frame; angle = 0.0; break;
        default:            col = 7; angle = p->anim * 720.0; break;
        }
        render_sprite_ex(TEX_EFFECTS, col * 16, 0, 16, 16,
                         (int)x - 8 - cam_x, (int)y - 8 - cam_y, 16, 16,
                         angle, SDL_FLIP_NONE, COLOR_WHITE_MOD);
    }

    for (int i = 0; i < MAX_EFFECTS; i++) {
        const Effect *e = &c->effects[i];
        if (!e->active) continue;
        float t = e->time / EFFECT_DURATION;
        int col = e->kind == EFFECT_SPARK ? clampi((int)(t * 3), 0, 2) : 3 + clampi((int)(t * 4), 0, 3);
        render_sprite(TEX_EFFECTS, col * 16, 16, 16, 16,
                      (int)e->x - 8 - cam_x, (int)e->y - 8 - cam_y, SDL_FLIP_NONE);
    }
}

void combat_render_texts(const CombatState *c, int cam_x, int cam_y)
{
    for (int i = 0; i < MAX_FLOAT_TEXTS; i++) {
        const FloatText *t = &c->texts[i];
        if (!t->active) continue;
        SDL_Color color = t->color;
        float fade = 1.0f - t->time / TEXT_DURATION;
        color.a = (Uint8)clampi((int)(fade * 400.0f), 0, 255);
        text_draw_shadow(FONT_BOLD, t->text, (int)t->x - cam_x, (int)t->y - cam_y, color, ALIGN_CENTER);
    }
}

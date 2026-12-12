#include "world.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "audio.h"
#include "input.h"
#include "render.h"
#include "text.h"

#define TOAST_DURATION    3.2f
#define FADE_SPEED        4.0f
#define PICKUP_LIFE      30.0f
#define FIREBALL_SPEED  190.0f
#define LIGHT_SIZE      320

static SDL_Texture *s_light = NULL;   /* gradiente radial para mapas escuros */

/* ------------------------------------------------------------------ */
/* Utilidades                                                          */
/* ------------------------------------------------------------------ */

void world_toast(World *w, SDL_Color color, const char *fmt, ...)
{
    /* empurra as mensagens antigas para baixo */
    for (int i = MAX_TOASTS - 1; i > 0; i--) {
        w->toasts[i] = w->toasts[i - 1];
    }
    va_list args;
    va_start(args, fmt);
    vsnprintf(w->toasts[0].text, sizeof w->toasts[0].text, fmt, args);
    va_end(args);
    w->toasts[0].time = TOAST_DURATION;
    w->toasts[0].color = color;
}

bool world_flag(const World *w, int flag)
{
    return flag >= 0 && flag < MAX_FLAGS && w->flags[flag] != 0;
}

void world_set_flag(World *w, int flag)
{
    if (flag >= 0 && flag < MAX_FLAGS) {
        w->flags[flag] = 1;
    }
}

static void player_feet_to_pixels(int tx, int ty, float *px, float *py)
{
    *px = (float)(tx * TILE_SIZE + (TILE_SIZE - PLAYER_HITBOX_W) / 2);
    *py = (float)(ty * TILE_SIZE + TILE_SIZE - PLAYER_HITBOX_H - 1);
}

/* ------------------------------------------------------------------ */
/* Colisao                                                             */
/* ------------------------------------------------------------------ */

static bool hits_static_entities(const World *w, float x, float y, float width, float height,
                                 const Npc *ignore)
{
    for (int i = 0; i < MAX_CHESTS; i++) {
        const Chest *c = &w->chests[i];
        if (c->active && rects_overlap(x, y, width, height, (float)(c->tx * TILE_SIZE + 2),
                                       (float)(c->ty * TILE_SIZE + 4), 12.0f, 11.0f)) {
            return true;
        }
    }
    for (int i = 0; i < MAX_NPCS; i++) {
        const Npc *n = &w->npcs[i];
        if (n->active && n != ignore &&
            rects_overlap(x, y, width, height, n->x, n->y, NPC_HITBOX_W, NPC_HITBOX_H)) {
            return true;
        }
    }
    return false;
}

bool world_collides(void *ctx, float x, float y, float w, float h)
{
    const World *world = ctx;
    return map_area_solid(&world->map, x, y, w, h) || hits_static_entities(world, x, y, w, h, NULL);
}

bool world_collides_enemy(void *ctx, float x, float y, float w, float h)
{
    return world_collides(ctx, x, y, w, h);
}

/* NPCs colidem com o mapa, baus, outros NPCs e o heroi */
static const Npc *s_moving_npc = NULL;
static bool world_collides_npc(void *ctx, float x, float y, float w, float h)
{
    const World *world = ctx;
    const Player *p = &world->player;
    return map_area_solid(&world->map, x, y, w, h) ||
           hits_static_entities(world, x, y, w, h, s_moving_npc) ||
           rects_overlap(x, y, w, h, p->x, p->y, PLAYER_HITBOX_W, PLAYER_HITBOX_H);
}

/* ------------------------------------------------------------------ */
/* Partida e mapas                                                     */
/* ------------------------------------------------------------------ */

void world_new_game(World *w)
{
    SDL_memset(w, 0, sizeof *w);
    player_init(&w->player);
    inventory_clear(&w->inventory);
    equipment_clear(&w->equipment);
    quest_log_clear(&w->quests);

    w->equipment.slots[EQUIP_WEAPON] = ITEM_WOOD_SWORD;
    w->equipment.slots[EQUIP_ARMOR] = ITEM_CLOTH_ARMOR;
    inventory_add(&w->inventory, ITEM_POTION, 3);
    inventory_add(&w->inventory, ITEM_HERB, 2);
    world_refresh_stats(w);
    w->player.hp = w->player.max_hp;
    w->player.mp = w->player.max_mp;

    /* carrega a vila e coloca o heroi no ponto inicial definido no mapa */
    world_enter_map_tile(w, MAP_VILLAGE, 0, 0, DIR_DOWN);
    float px, py;
    player_feet_to_pixels(w->map.start_x, w->map.start_y, &px, &py);
    player_place_pixels(&w->player, px, py, DIR_DOWN);
    camera_snap(&w->camera, player_center_x(&w->player), player_center_y(&w->player),
                map_pixel_width(&w->map), map_pixel_height(&w->map));

    /* introducao */
    world_set_flag(w, FLAG_INTRO_SEEN);
    Dialog *d = &w->dialog;
    dialog_begin(d, "Lendas de Eldoria");
    dialog_add_line(d, "Há muito tempo, Eldoria era um reino de luz e paz...");
    dialog_add_line(d, "Mas um Rei Sombrio tomou o castelo do leste, e as trevas começaram "
                       "a se espalhar pelas terras.");
    dialog_add_line(d, "Você desperta na Vila de Aurora. Quem tem um \"!\" sobre a cabeça "
                       "precisa da sua ajuda.");
    dialog_add_line(d, "Mova-se com WASD, fale com E, ataque com J, magia com K, poção com Q, "
                       "inventário com I e menu com Esc. Boa sorte, herói!");
}

void world_enter_map(World *w, MapId id, float px, float py, Direction dir)
{
    if (!map_load(&w->map, id)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Falha ao carregar o mapa %s", map_key(id));
    }

    SDL_memset(w->enemies, 0, sizeof w->enemies);
    SDL_memset(w->npcs, 0, sizeof w->npcs);
    SDL_memset(w->chests, 0, sizeof w->chests);
    SDL_memset(w->signs, 0, sizeof w->signs);
    SDL_memset(w->pickups, 0, sizeof w->pickups);
    combat_clear(&w->combat);
    w->boss = NULL;
    w->boss_awake = false;

    int ne = 0, nn = 0, nc = 0, ns = 0;
    for (int i = 0; i < w->map.spawn_count; i++) {
        const MapSpawn *s = &w->map.spawns[i];
        switch (s->kind) {
        case SPAWN_NPC: {
            NpcType type = npc_type_from_key(s->key);
            if (type == NPC_NONE || nn >= MAX_NPCS) {
                SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "NPC ignorado: %s", s->key);
                break;
            }
            npc_spawn(&w->npcs[nn++], type, s->x, s->y);
            break;
        }
        case SPAWN_ENEMY: {
            EnemyType type = enemy_type_from_key(s->key);
            if (type == ENEMY_NONE || ne >= MAX_ENEMIES) {
                SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Inimigo ignorado: %s", s->key);
                break;
            }
            if (enemy_def(type)->ai == AI_BOSS) {
                if (world_flag(w, FLAG_BOSS_DEFEATED)) break;
                w->boss = &w->enemies[ne];
            }
            enemy_spawn(&w->enemies[ne++], type, s->x, s->y);
            break;
        }
        case SPAWN_CHEST: {
            ItemId item = item_from_key(s->key);
            if (item == ITEM_NONE || nc >= MAX_CHESTS) {
                SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Bau ignorado: %s", s->key);
                break;
            }
            Chest *c = &w->chests[nc++];
            c->active = true;
            c->tx = s->x;
            c->ty = s->y;
            c->item = item;
            c->quantity = s->quantity > 0 ? s->quantity : 1;
            c->flag = s->flag;
            break;
        }
        case SPAWN_SIGN: {
            if (ns >= MAX_SIGNS) break;
            Sign *sg = &w->signs[ns++];
            sg->active = true;
            sg->tx = s->x;
            sg->ty = s->y;
            SDL_strlcpy(sg->text, s->text, sizeof sg->text);
            break;
        }
        }
    }

    player_place_pixels(&w->player, px, py, dir);
    camera_snap(&w->camera, player_center_x(&w->player), player_center_y(&w->player),
                map_pixel_width(&w->map), map_pixel_height(&w->map));
    w->time = 0.0f;
    w->banner_timer = 3.0f;
    w->warp_armed = false;
    audio_play_music(w->map.music, true);
}

void world_enter_map_tile(World *w, MapId id, int tx, int ty, Direction dir)
{
    float px, py;
    player_feet_to_pixels(tx, ty, &px, &py);
    world_enter_map(w, id, px, py, dir);
}

/* ------------------------------------------------------------------ */
/* Recompensas                                                         */
/* ------------------------------------------------------------------ */

void world_refresh_stats(World *w)
{
    player_recalc_stats(&w->player, &w->equipment);
}

void world_give_xp(World *w, int xp)
{
    Player *p = &w->player;
    int levels = player_add_xp(p, xp);
    if (levels > 0) {
        world_refresh_stats(w);
        p->hp = p->max_hp;
        p->mp = p->max_mp;
        w->levelup_timer = 2.0f;
        audio_play_sfx(SFX_LEVELUP);
        world_toast(w, COLOR_GREEN, "Você subiu para o nível %d!", p->level);
        combat_float_text(&w->combat, player_center_x(p), p->y - 30, COLOR_GREEN, "NÍVEL %d", p->level);
    }
}

void world_give_gold(World *w, int gold)
{
    w->player.gold = clampi(w->player.gold + gold, 0, 999999);
}

void world_spawn_pickup(World *w, float x, float y, ItemId item, int amount)
{
    for (int i = 0; i < MAX_PICKUPS; i++) {
        Pickup *p = &w->pickups[i];
        if (!p->active) {
            p->active = true;
            p->x = x + rand_float(-6.0f, 6.0f);
            p->y = y + rand_float(-3.0f, 5.0f);
            p->z = 2.0f;
            p->vz = rand_float(50.0f, 80.0f);
            p->item = item;
            p->amount = amount;
            p->life = PICKUP_LIFE;
            return;
        }
    }
    /* sem espaco: entrega direto */
    if (item == ITEM_NONE) world_give_gold(w, amount);
}

void world_give_item(World *w, ItemId item, int qty)
{
    int left = inventory_add(&w->inventory, item, qty);
    if (left > 0) {
        world_spawn_pickup(w, player_center_x(&w->player), w->player.y + 4, item, left);
        world_toast(w, COLOR_ORANGE, "Mochila cheia! %s caiu no chão.", item_def(item)->name);
    }
}

/* ------------------------------------------------------------------ */
/* Missoes                                                             */
/* ------------------------------------------------------------------ */

bool world_quest_requirement_met(const World *w, const char *quest_key)
{
    if (quest_key == NULL || quest_key[0] == '\0') return true;
    QuestId q = quest_from_key(quest_key);
    return q == QUEST_NONE || w->quests.status[q] == QUEST_DONE;
}

void world_accept_quest(World *w, QuestId q)
{
    if ((int)q < 0 || q >= QUEST_COUNT) return;
    quest_accept(&w->quests, q);
    const QuestDef *def = quest_def(q);
    /* caso o chefe ja tenha sido derrotado antes de aceitar */
    if (def->type == QUEST_KILL && def->target == ENEMY_DARK_KING && world_flag(w, FLAG_BOSS_DEFEATED)) {
        w->quests.progress[q] = def->amount;
    }
    audio_play_sfx(SFX_QUEST);
    world_toast(w, COLOR_GOLD, "Nova missão: %s", def->title);
}

void world_complete_quest(World *w, QuestId q)
{
    if ((int)q < 0 || q >= QUEST_COUNT || w->quests.status[q] != QUEST_ACTIVE) return;
    const QuestDef *def = quest_def(q);
    if (def->type == QUEST_COLLECT) {
        inventory_remove(&w->inventory, (ItemId)def->target, def->amount);
    }
    w->quests.status[q] = QUEST_DONE;
    audio_play_sfx(SFX_QUEST);
    world_toast(w, COLOR_GOLD, "Missão concluída: %s", def->title);

    if (def->reward_gold > 0) {
        world_give_gold(w, def->reward_gold);
        world_toast(w, COLOR_GOLD, "+%d moedas", def->reward_gold);
    }
    if (def->reward_item != ITEM_NONE && def->reward_qty > 0) {
        world_give_item(w, def->reward_item, def->reward_qty);
        world_toast(w, COLOR_WHITE, "Recebeu: %s x%d", item_def(def->reward_item)->name, def->reward_qty);
    }
    if (def->reward_xp > 0) {
        world_give_xp(w, def->reward_xp);
    }
    if (def->next_auto != QUEST_NONE) {
        world_accept_quest(w, def->next_auto);
    }
    if (q == QUEST_DARK_KING) {
        w->request = REQUEST_VICTORY;
    }
}

void world_on_enemy_killed(World *w, Enemy *e)
{
    const EnemyDef *def = enemy_def(e->type);
    float cx = enemy_center_x(e), cy = enemy_center_y(e);

    world_give_xp(w, def->xp);
    combat_float_text(&w->combat, cx, cy - 20, COLOR_GREEN, "+%d XP", def->xp);

    int gold = rand_int(def->gold_min, def->gold_max);
    if (gold > 0) {
        world_spawn_pickup(w, cx, cy, ITEM_NONE, gold);
    }
    if (def->drop != ITEM_NONE && rand_int(1, 100) <= def->drop_chance) {
        world_spawn_pickup(w, cx, cy, def->drop, 1);
    }

    QuestId reached = quest_on_enemy_killed(&w->quests, e->type);
    if (reached != QUEST_NONE) {
        const QuestDef *q = quest_def(reached);
        world_toast(w, COLOR_GOLD, "Objetivo cumprido! Fale com %s.", npc_def(q->giver)->name);
    } else {
        for (int i = 0; i < QUEST_COUNT; i++) {
            const QuestDef *q = quest_def((QuestId)i);
            if (w->quests.status[i] == QUEST_ACTIVE && q->type == QUEST_KILL && q->target == (int)e->type) {
                world_toast(w, COLOR_WHITE, "%s: %d/%d", q->title, w->quests.progress[i], q->amount);
            }
        }
    }

    if (def->ai == AI_BOSS) {
        world_set_flag(w, FLAG_BOSS_DEFEATED);
        w->boss_awake = false;
        camera_shake(&w->camera, 5.0f, 1.2f);
        world_toast(w, COLOR_GOLD, "Você derrotou o Rei Sombrio! Volte ao Ancião.");
        audio_play_music(w->map.music, true);
    }
}

/* ------------------------------------------------------------------ */
/* Itens                                                               */
/* ------------------------------------------------------------------ */

bool world_use_item(World *w, int slot)
{
    if (slot < 0 || slot >= INVENTORY_SIZE) return false;
    ItemStack *stack = &w->inventory.slots[slot];
    if (stack->item == ITEM_NONE) return false;
    const ItemDef *def = item_def(stack->item);
    Player *p = &w->player;

    if (def->type == ITEM_TYPE_CONSUMABLE) {
        bool hp_full = def->heal_hp == 0 || p->hp >= p->max_hp;
        bool mp_full = def->heal_mp == 0 || p->mp >= p->max_mp;
        if (hp_full && mp_full) {
            audio_play_sfx(SFX_ERROR);
            world_toast(w, COLOR_GRAY, "Você não precisa disso agora.");
            return false;
        }
        player_heal(p, def->heal_hp, def->heal_mp);
        audio_play_sfx(SFX_POTION);
        if (def->heal_hp > 0) {
            combat_float_text(&w->combat, player_center_x(p), p->y - 22, COLOR_GREEN, "+%d", def->heal_hp);
        }
        if (def->heal_mp > 0) {
            combat_float_text(&w->combat, player_center_x(p) + 8, p->y - 14, COLOR_BLUE, "+%d", def->heal_mp);
        }
        inventory_remove_at(&w->inventory, slot, 1);
        return true;
    }

    if (item_is_equipment(stack->item)) {
        ItemId item = stack->item;
        if (equipment_equip_from_inventory(&w->equipment, &w->inventory, slot)) {
            world_refresh_stats(w);
            audio_play_sfx(SFX_MENU_SELECT);
            world_toast(w, COLOR_WHITE, "Equipado: %s", item_def(item)->name);
            return true;
        }
    }

    audio_play_sfx(SFX_ERROR);
    world_toast(w, COLOR_GRAY, "%s não pode ser usado.", def->name);
    return false;
}

static void quick_potion(World *w)
{
    Player *p = &w->player;
    int missing = p->max_hp - p->hp;
    ItemId order[4];
    if (missing >= 100) {
        order[0] = ITEM_HI_POTION; order[1] = ITEM_POTION; order[2] = ITEM_HERB;
    } else if (missing >= 30) {
        order[0] = ITEM_POTION; order[1] = ITEM_HI_POTION; order[2] = ITEM_HERB;
    } else {
        order[0] = ITEM_HERB; order[1] = ITEM_POTION; order[2] = ITEM_HI_POTION;
    }
    order[3] = ITEM_NONE;

    if (missing <= 0) {
        world_toast(w, COLOR_GRAY, "Sua vida já está cheia.");
        return;
    }
    for (int i = 0; order[i] != ITEM_NONE; i++) {
        for (int s = 0; s < INVENTORY_SIZE; s++) {
            if (w->inventory.slots[s].item == order[i]) {
                world_use_item(w, s);
                return;
            }
        }
    }
    audio_play_sfx(SFX_ERROR);
    world_toast(w, COLOR_RED, "Você não tem poções!");
}

/* ------------------------------------------------------------------ */
/* Interacao                                                           */
/* ------------------------------------------------------------------ */

static void open_chest(World *w, Chest *c)
{
    if (world_flag(w, c->flag)) {
        world_toast(w, COLOR_GRAY, "O baú está vazio.");
        return;
    }
    world_set_flag(w, c->flag);
    audio_play_sfx(SFX_CHEST);
    world_give_item(w, c->item, c->quantity);
    world_toast(w, COLOR_GOLD, "Você encontrou: %s x%d", item_def(c->item)->name, c->quantity);
}

static void try_interact(World *w)
{
    Player *p = &w->player;
    float fx = player_center_x(p) + dir_dx(p->dir) * 12.0f;
    float fy = p->y + PLAYER_HITBOX_H / 2.0f + dir_dy(p->dir) * 12.0f;
    float rx = fx - 7.0f, ry = fy - 7.0f, rw = 14.0f, rh = 14.0f;

    for (int i = 0; i < MAX_NPCS; i++) {
        Npc *n = &w->npcs[i];
        if (n->active && rects_overlap(rx, ry, rw, rh, n->x - 2, n->y - 14, NPC_HITBOX_W + 4, NPC_HITBOX_H + 16)) {
            npc_interact(w, n);
            return;
        }
    }
    for (int i = 0; i < MAX_CHESTS; i++) {
        Chest *c = &w->chests[i];
        if (c->active && rects_overlap(rx, ry, rw, rh, (float)(c->tx * TILE_SIZE),
                                       (float)(c->ty * TILE_SIZE), TILE_SIZE, TILE_SIZE)) {
            open_chest(w, c);
            return;
        }
    }
    for (int i = 0; i < MAX_SIGNS; i++) {
        Sign *s = &w->signs[i];
        if (s->active && rects_overlap(rx, ry, rw, rh, (float)(s->tx * TILE_SIZE),
                                       (float)(s->ty * TILE_SIZE), TILE_SIZE, TILE_SIZE)) {
            dialog_begin(&w->dialog, "Placa");
            dialog_add_line(&w->dialog, "%s", s->text);
            return;
        }
    }
}

static void handle_dialog_closed(World *w)
{
    Dialog *d = &w->dialog;
    d->just_closed = false;
    switch (d->action) {
    case DLG_ACTION_ACCEPT_QUEST:
        if (!d->has_choice || d->choice == 0) {
            world_accept_quest(w, (QuestId)d->action_param);
        }
        break;
    case DLG_ACTION_COMPLETE_QUEST:
        world_complete_quest(w, (QuestId)d->action_param);
        break;
    case DLG_ACTION_OPEN_SHOP:
        w->request = REQUEST_SHOP;
        w->request_param = d->action_param;
        break;
    case DLG_ACTION_HEAL:
        player_heal(&w->player, w->player.max_hp, w->player.max_mp);
        audio_play_sfx(SFX_POTION);
        world_toast(w, COLOR_GREEN, "Vida e mana restauradas.");
        break;
    case DLG_ACTION_NONE:
        break;
    }
    d->action = DLG_ACTION_NONE;
}

/* ------------------------------------------------------------------ */
/* Atualizacao                                                         */
/* ------------------------------------------------------------------ */

static void update_pickups(World *w, float dt)
{
    Player *p = &w->player;
    for (int i = 0; i < MAX_PICKUPS; i++) {
        Pickup *k = &w->pickups[i];
        if (!k->active) continue;
        k->life -= dt;
        if (k->life <= 0.0f) {
            k->active = false;
            continue;
        }
        if (k->z > 0.0f || k->vz > 0.0f) {
            k->z += k->vz * dt;
            k->vz -= 260.0f * dt;
            if (k->z <= 0.0f) {
                k->z = 0.0f;
                k->vz = (k->vz < -40.0f) ? -k->vz * 0.35f : 0.0f;
            }
            continue;
        }
        if (p->state == PLAYER_DEAD ||
            !rects_overlap(p->x - 3, p->y - 6, PLAYER_HITBOX_W + 6, PLAYER_HITBOX_H + 8,
                           k->x - 5, k->y - 5, 10, 10)) {
            continue;
        }
        if (k->item == ITEM_NONE) {
            world_give_gold(w, k->amount);
            audio_play_sfx(SFX_COIN);
            combat_float_text(&w->combat, k->x, k->y - 14, COLOR_GOLD, "+%d", k->amount);
            k->active = false;
        } else if (inventory_can_add(&w->inventory, k->item, k->amount)) {
            inventory_add(&w->inventory, k->item, k->amount);
            audio_play_sfx(SFX_PICKUP);
            world_toast(w, COLOR_WHITE, "+ %s", item_def(k->item)->name);
            k->active = false;
        }
    }
}

static void update_warps(World *w)
{
    Player *p = &w->player;
    const Warp *warp = map_warp_at(&w->map, p->x, p->y, PLAYER_HITBOX_W, PLAYER_HITBOX_H);

    if (!w->warp_armed) {
        if (warp == NULL) w->warp_armed = true;   /* saiu da area de chegada */
        return;
    }
    if (warp == NULL || p->state == PLAYER_DEAD) {
        return;
    }
    if (!world_quest_requirement_met(w, warp->required_quest)) {
        /* barreira: empurra de volta */
        p->x = p->prev_x;
        p->y = p->prev_y;
        if (w->toasts[0].time < TOAST_DURATION - 1.5f || strstr(w->toasts[0].text, "barreira") == NULL) {
            audio_play_sfx(SFX_ERROR);
            world_toast(w, COLOR_PURPLE, "Uma barreira mágica bloqueia o caminho.");
        }
        return;
    }
    w->transitioning = true;
    w->fade_dir = 1;
    w->next_map = warp->target;
    player_feet_to_pixels(warp->target_x, warp->target_y, &w->next_x, &w->next_y);
    w->next_dir = warp->facing;
    audio_play_sfx(SFX_DOOR);
}

void world_update(World *w, float dt)
{
    w->time += dt;
    w->play_time += dt;
    if (w->banner_timer > 0.0f) w->banner_timer -= dt;
    if (w->levelup_timer > 0.0f) w->levelup_timer -= dt;
    for (int i = 0; i < MAX_TOASTS; i++) {
        if (w->toasts[i].time > 0.0f) w->toasts[i].time -= dt;
    }

    /* Transicao com fade */
    if (w->transitioning) {
        w->fade += (float)w->fade_dir * FADE_SPEED * dt;
        if (w->fade_dir > 0 && w->fade >= 1.0f) {
            w->fade = 1.0f;
            w->fade_dir = -1;
            world_enter_map(w, w->next_map, w->next_x, w->next_y, w->next_dir);
        } else if (w->fade_dir < 0 && w->fade <= 0.0f) {
            w->fade = 0.0f;
            w->transitioning = false;
        }
        return;
    }

    /* Dialogo congela o mundo */
    if (w->dialog.active) {
        dialog_update(&w->dialog, dt);
        if (w->dialog.just_closed) {
            handle_dialog_closed(w);
        }
        return;
    }

    Player *p = &w->player;

    if (p->state == PLAYER_DEAD) {
        w->death_timer -= dt;
        if (w->death_timer <= 0.0f && w->request == REQUEST_NONE) {
            w->request = REQUEST_GAME_OVER;
        }
    } else {
        PlayerAction action = player_update(p, world_collides, w, dt);
        if (action == PLAYER_ACTION_CAST) {
            float sx = player_center_x(p) + dir_dx(p->dir) * 8.0f;
            float sy = p->y - 6.0f + dir_dy(p->dir) * 8.0f;
            combat_spawn_projectile(&w->combat, PROJ_FIREBALL, sx, sy,
                                    dir_dx(p->dir) * FIREBALL_SPEED, dir_dy(p->dir) * FIREBALL_SPEED,
                                    p->atk + p->level * 2 + 4, false);
            audio_play_sfx(SFX_FIREBALL);
        } else if (action == PLAYER_ACTION_NO_MANA) {
            audio_play_sfx(SFX_ERROR);
            world_toast(w, COLOR_BLUE, "Mana insuficiente!");
        }

        if (input_pressed(ACTION_POTION)) {
            quick_potion(w);
        }
        if (input_pressed(ACTION_INTERACT) && p->state != PLAYER_ATTACK) {
            try_interact(w);
        }
    }

    for (int i = 0; i < MAX_NPCS; i++) {
        if (w->npcs[i].active && !w->dialog.active) {
            s_moving_npc = &w->npcs[i];
            npc_update(&w->npcs[i], world_collides_npc, w, dt);
        }
    }
    s_moving_npc = NULL;

    enemies_update(w, dt);
    combat_update(w, dt);
    update_pickups(w, dt);
    update_warps(w);

    camera_update(&w->camera, player_center_x(p), player_center_y(p),
                  map_pixel_width(&w->map), map_pixel_height(&w->map), dt);
}

WorldRequest world_take_request(World *w, int *param)
{
    WorldRequest r = w->request;
    if (param != NULL) *param = w->request_param;
    w->request = REQUEST_NONE;
    w->request_param = 0;
    return r;
}

/* ------------------------------------------------------------------ */
/* Renderizacao                                                        */
/* ------------------------------------------------------------------ */

static SDL_Texture *light_texture(void)
{
    if (s_light != NULL) return s_light;
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, LIGHT_SIZE, LIGHT_SIZE, 32, SDL_PIXELFORMAT_RGBA32);
    if (surface == NULL) return NULL;
    float r = LIGHT_SIZE / 2.0f;
    for (int y = 0; y < LIGHT_SIZE; y++) {
        Uint32 *row = (Uint32 *)((Uint8 *)surface->pixels + y * surface->pitch);
        for (int x = 0; x < LIGHT_SIZE; x++) {
            float dx = (x + 0.5f - r) / r, dy = (y + 0.5f - r) / r;
            float d = sqrtf(dx * dx + dy * dy);
            float a = clampf((d - 0.25f) / 0.75f, 0.0f, 1.0f);
            a = a * a * (3.0f - 2.0f * a);   /* smoothstep */
            row[x] = SDL_MapRGBA(surface->format, 4, 2, 12, (Uint8)(a * 255.0f));
        }
    }
    s_light = SDL_CreateTextureFromSurface(render_renderer(), surface);
    SDL_FreeSurface(surface);
    if (s_light != NULL) SDL_SetTextureBlendMode(s_light, SDL_BLENDMODE_BLEND);
    return s_light;
}

void world_free_resources(void)
{
    if (s_light != NULL) {
        SDL_DestroyTexture(s_light);
        s_light = NULL;
    }
}

static void render_darkness(const World *w, int cam_x, int cam_y, float alpha)
{
    if (w->map.ambient <= 0) return;
    SDL_Texture *light = light_texture();
    const Player *p = &w->player;
    int cx = (int)lerpf(p->prev_x, p->x, alpha) + PLAYER_HITBOX_W / 2 - cam_x;
    int cy = (int)lerpf(p->prev_y, p->y, alpha) - 4 - cam_y;
    int half = LIGHT_SIZE / 2;
    int x0 = cx - half, y0 = cy - half;
    SDL_Color dark = { 4, 2, 12, (Uint8)w->map.ambient };

    /* fora do circulo de luz */
    render_fill(0, 0, VIRTUAL_WIDTH, SDL_max(0, y0), dark);
    render_fill(0, y0 + LIGHT_SIZE, VIRTUAL_WIDTH, SDL_max(0, VIRTUAL_HEIGHT - y0 - LIGHT_SIZE), dark);
    render_fill(0, y0, SDL_max(0, x0), LIGHT_SIZE, dark);
    render_fill(x0 + LIGHT_SIZE, y0, SDL_max(0, VIRTUAL_WIDTH - x0 - LIGHT_SIZE), LIGHT_SIZE, dark);

    if (light != NULL) {
        SDL_Rect dst = { x0, y0, LIGHT_SIZE, LIGHT_SIZE };
        SDL_SetTextureAlphaMod(light, (Uint8)w->map.ambient);
        SDL_RenderCopy(render_renderer(), light, NULL, &dst);
    }
}

typedef struct DrawItem {
    float y;
    int   kind;   /* 0 heroi, 1 npc, 2 inimigo */
    int   index;
} DrawItem;

void world_render(World *w, float alpha)
{
    int cx, cy;
    camera_offset(&w->camera, alpha, &cx, &cy);

    map_render(&w->map, cx, cy, w->time);

    /* barreiras em caminhos bloqueados */
    for (int i = 0; i < w->map.warp_count; i++) {
        const Warp *wp = &w->map.warps[i];
        if (world_quest_requirement_met(w, wp->required_quest)) continue;
        Uint8 a = (Uint8)(150 + 80 * sinf(w->time * 3.0f));
        for (int ty = wp->y; ty < wp->y + wp->h; ty++) {
            for (int tx = wp->x; tx < wp->x + wp->w; tx++) {
                render_sprite_ex(TEX_TILESET, (TILE_BARRIER % 16) * TILE_SIZE, (TILE_BARRIER / 16) * TILE_SIZE,
                                 TILE_SIZE, TILE_SIZE, tx * TILE_SIZE - cx, ty * TILE_SIZE - cy,
                                 TILE_SIZE, TILE_SIZE, 0.0, SDL_FLIP_NONE, (SDL_Color){ 255, 255, 255, a });
            }
        }
    }

    for (int i = 0; i < MAX_CHESTS; i++) {
        const Chest *c = &w->chests[i];
        if (!c->active) continue;
        render_tile(world_flag(w, c->flag) ? TILE_CHEST_OPEN : TILE_CHEST_CLOSED,
                    c->tx * TILE_SIZE - cx, c->ty * TILE_SIZE - cy);
    }

    for (int i = 0; i < MAX_PICKUPS; i++) {
        const Pickup *k = &w->pickups[i];
        if (!k->active) continue;
        if (k->life < 3.0f && ((int)(k->life * 10.0f) % 2) == 0) continue;
        int px = (int)k->x - cx, py = (int)k->y - cy;
        render_sprite(TEX_EFFECTS, 8 * 16, 16, 16, 16, px - 8, py - 8, SDL_FLIP_NONE);
        int bob = (int)k->z + (k->z <= 0.0f ? (int)(sinf(w->time * 4.0f + (float)i) * 1.5f) : 0);
        if (k->item == ITEM_NONE) {
            render_sprite_ex(TEX_EFFECTS, 7 * 16, 16, 16, 16, px - 5, py - 10 - bob, 10, 10,
                             0.0, SDL_FLIP_NONE, COLOR_WHITE_MOD);
        } else {
            render_item_icon(item_def(k->item)->icon, px - 8, py - 14 - bob);
        }
    }

    /* entidades ordenadas pela altura dos pes (quem esta mais abaixo fica na frente) */
    DrawItem items[1 + MAX_NPCS + MAX_ENEMIES];
    int count = 0;
    items[count++] = (DrawItem){ w->player.y, 0, 0 };
    for (int i = 0; i < MAX_NPCS; i++) {
        if (w->npcs[i].active) items[count++] = (DrawItem){ w->npcs[i].y, 1, i };
    }
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (w->enemies[i].active) items[count++] = (DrawItem){ w->enemies[i].y, 2, i };
    }
    for (int i = 1; i < count; i++) {
        DrawItem key = items[i];
        int j = i - 1;
        while (j >= 0 && items[j].y > key.y) {
            items[j + 1] = items[j];
            j--;
        }
        items[j + 1] = key;
    }
    for (int i = 0; i < count; i++) {
        switch (items[i].kind) {
        case 0:
            player_render(&w->player, cx, cy, alpha);
            break;
        case 1: {
            const Npc *n = &w->npcs[items[i].index];
            npc_render(n, cx, cy, alpha, npc_marker(w, n), w->time);
            break;
        }
        default:
            enemy_render(&w->enemies[items[i].index], cx, cy, alpha);
            break;
        }
    }

    combat_render(&w->combat, cx, cy, alpha);
    render_darkness(w, cx, cy, alpha);
    combat_render_texts(&w->combat, cx, cy);
}

void world_render_fade(const World *w)
{
    if (w->fade > 0.0f) {
        render_fill(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT,
                    (SDL_Color){ 0, 0, 0, (Uint8)clampi((int)(w->fade * 255.0f), 0, 255) });
    }
}

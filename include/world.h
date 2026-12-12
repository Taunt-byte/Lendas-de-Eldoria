#ifndef ELDORIA_WORLD_H
#define ELDORIA_WORLD_H

#include "camera.h"
#include "combat.h"
#include "dialog.h"
#include "enemies.h"
#include "equipment.h"
#include "inventory.h"
#include "map.h"
#include "npc.h"
#include "player.h"
#include "quest.h"

/*
 * Modulo World
 * Agrega o estado de uma partida (mapa atual, heroi, mochila, missoes,
 * inimigos, NPCs, baus, itens no chao) e coordena os subsistemas:
 * troca de mapa com fade, interacao, uso de itens, recompensas e
 * pedidos para o Game (abrir loja, game over, vitoria).
 */

#define MAX_ENEMIES   64
#define MAX_NPCS      16
#define MAX_CHESTS    16
#define MAX_SIGNS     16
#define MAX_PICKUPS   48
#define MAX_FLAGS     256
#define MAX_TOASTS    4

/* Flags especiais (baus usam 1..199, definidos nos mapas) */
#define FLAG_BOSS_DEFEATED 250
#define FLAG_INTRO_SEEN    251

typedef struct Chest {
    bool   active;
    int    tx, ty;
    ItemId item;
    int    quantity;
    int    flag;
} Chest;

typedef struct Sign {
    bool active;
    int  tx, ty;
    char text[MAP_TEXT_LEN];
} Sign;

typedef struct Pickup {
    bool   active;
    float  x, y;        /* centro no chao */
    float  z, vz;       /* altura do "pulo" ao cair */
    ItemId item;        /* ITEM_NONE = moedas */
    int    amount;
    float  life;
} Pickup;

typedef struct Toast {
    char      text[96];
    float     time;
    SDL_Color color;
} Toast;

typedef enum WorldRequest {
    REQUEST_NONE = 0,
    REQUEST_SHOP,
    REQUEST_GAME_OVER,
    REQUEST_VICTORY
} WorldRequest;

typedef struct World {
    Map         map;
    Camera      camera;
    Player      player;
    Inventory   inventory;
    Equipment   equipment;
    QuestLog    quests;
    CombatState combat;
    Dialog      dialog;

    Enemy  enemies[MAX_ENEMIES];
    Npc    npcs[MAX_NPCS];
    Chest  chests[MAX_CHESTS];
    Sign   signs[MAX_SIGNS];
    Pickup pickups[MAX_PICKUPS];
    Uint8  flags[MAX_FLAGS];
    Toast  toasts[MAX_TOASTS];

    float  time;            /* tempo do mapa atual (animacoes) */
    double play_time;       /* tempo total de jogo (save) */
    float  banner_timer;    /* nome do mapa ao entrar */
    float  levelup_timer;

    /* transicao entre mapas */
    bool      transitioning;
    float     fade;         /* 0 = visivel, 1 = preto */
    int       fade_dir;     /* +1 escurecendo, -1 clareando */
    MapId     next_map;
    float     next_x, next_y;
    Direction next_dir;
    bool      warp_armed;   /* so dispara depois de sair da area do warp */

    float  death_timer;
    Enemy *boss;            /* chefe do mapa atual (ou NULL) */
    bool   boss_awake;

    WorldRequest request;
    int          request_param;
} World;

void world_new_game(World *w);

/* Troca imediata de mapa (sem fade). Posicao em pixels da hitbox do heroi. */
void world_enter_map(World *w, MapId map, float px, float py, Direction dir);
void world_enter_map_tile(World *w, MapId map, int tx, int ty, Direction dir);

void world_update(World *w, float dt);
void world_render(World *w, float alpha);
void world_render_fade(const World *w);   /* escurecimento da transicao */
void world_free_resources(void);          /* texturas criadas pelo World */

void world_toast(World *w, SDL_Color color, const char *fmt, ...);

/* Testes de colisao no formato CollisionFn (ctx = World*) */
bool world_collides(void *ctx, float x, float y, float w, float h);
bool world_collides_enemy(void *ctx, float x, float y, float w, float h);

bool world_flag(const World *w, int flag);
void world_set_flag(World *w, int flag);

void world_refresh_stats(World *w);
void world_give_xp(World *w, int xp);
void world_give_gold(World *w, int gold);
/* Guarda na mochila; o que nao couber cai no chao. */
void world_give_item(World *w, ItemId item, int qty);
void world_spawn_pickup(World *w, float x, float y, ItemId item, int amount);

/* Usa/equipa o item do slot. Retorna true se teve efeito. */
bool world_use_item(World *w, int inv_slot);

void world_accept_quest(World *w, QuestId q);
void world_complete_quest(World *w, QuestId q);
bool world_quest_requirement_met(const World *w, const char *quest_key);

void world_on_enemy_killed(World *w, Enemy *e);

/* Le e limpa o pedido pendente para o Game. */
WorldRequest world_take_request(World *w, int *param);

#endif /* ELDORIA_WORLD_H */

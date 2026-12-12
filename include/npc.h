#ifndef ELDORIA_NPC_H
#define ELDORIA_NPC_H

#include "common.h"

/*
 * Modulo NPC
 * Personagens nao jogaveis: dados (nome, aparencia, funcao, falas),
 * comportamento (parado ou passeando) e conversa. A conversa consulta
 * missoes e abre lojas, por isso npc_interact recebe o World.
 */

struct World;

#define NPC_HITBOX_W 12
#define NPC_HITBOX_H 8

typedef enum NpcType {
    NPC_NONE = -1,
    NPC_ELDER = 0,
    NPC_MERCHANT,
    NPC_BLACKSMITH,
    NPC_PRIESTESS,
    NPC_FARMER,
    NPC_HUNTER,
    NPC_GUARD,
    NPC_CHILD,
    NPC_GHOST,
    NPC_TYPE_COUNT
} NpcType;

typedef enum NpcRole {
    ROLE_TALK = 0,
    ROLE_SHOP,
    ROLE_HEALER
} NpcRole;

typedef enum NpcMarker {
    MARKER_NONE = 0,
    MARKER_QUEST_AVAILABLE,   /* "!" */
    MARKER_QUEST_READY        /* "?" */
} NpcMarker;

#define NPC_MAX_LINES 3

typedef struct NpcDef {
    const char *key;
    const char *name;
    int         sprite_row;
    NpcRole     role;
    int         shop;          /* ShopId quando role == ROLE_SHOP */
    bool        wanders;
    const char *lines[NPC_MAX_LINES];
} NpcDef;

typedef struct Npc {
    bool      active;
    NpcType   type;
    float     x, y, prev_x, prev_y;
    float     home_x, home_y;
    Direction dir;
    bool      moving;
    float     move_timer;
    float     anim_timer;
    int       anim_frame;
    float     vx, vy;
} Npc;

const NpcDef *npc_def(NpcType type);
NpcType npc_type_from_key(const char *key);

void npc_spawn(Npc *npc, NpcType type, int tile_x, int tile_y);
void npc_update(Npc *npc, CollisionFn collide, void *ctx, float dt);
void npc_face(Npc *npc, float target_x, float target_y);

NpcMarker npc_marker(const struct World *world, const Npc *npc);

/* Monta o dialogo adequado (missao, loja, cura ou conversa). */
void npc_interact(struct World *world, Npc *npc);

void npc_render(const Npc *npc, int cam_x, int cam_y, float alpha, NpcMarker marker, float time);

#endif /* ELDORIA_NPC_H */

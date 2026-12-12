#include "npc.h"

#include <math.h>
#include <string.h>

#include "render.h"
#include "shop.h"
#include "text.h"
#include "world.h"

#define NPC_SPRITE_W 16
#define NPC_SPRITE_H 24
#define NPC_WALK_SPEED 26.0f
#define NPC_WANDER_RADIUS 40.0f

static const NpcDef s_npcs[NPC_TYPE_COUNT] = {
    [NPC_ELDER] = { "anciao", "Ancião Bartolomeu", 0, ROLE_TALK, 0, false,
        { "Eldoria já foi um reino de luz. Os heróis de antigamente protegiam estas terras.",
          "Que os ventos guiem seus passos, jovem herói.", NULL } },
    [NPC_MERCHANT] = { "mercadora", "Mercadora Lia", 1, ROLE_SHOP, SHOP_GENERAL, false,
        { "Bem-vindo! Poções fresquinhas, preparadas hoje de manhã!", NULL, NULL } },
    [NPC_BLACKSMITH] = { "ferreiro", "Ferreiro Duran", 2, ROLE_SHOP, SHOP_SMITH, false,
        { "Aço bom não se faz com pressa. Dê uma olhada nas minhas peças.", NULL, NULL } },
    [NPC_PRIESTESS] = { "sacerdotisa", "Sacerdotisa Elena", 3, ROLE_HEALER, 0, false,
        { "Que a luz de Eldoria restaure suas forças.",
          "Suas feridas foram curadas. Lembre-se de salvar sua jornada no menu (Esc).", NULL } },
    [NPC_FARMER] = { "fazendeiro", "Fazendeiro Tomé", 4, ROLE_TALK, 0, false,
        { "Graças a você, minhas plantações estão a salvo!",
          "Se precisar de ervas, a Lia vende na loja dela.", NULL } },
    [NPC_HUNTER] = { "cacadora", "Caçadora Mira", 5, ROLE_TALK, 0, false,
        { "Os lobos andam agressivos este ano. Corra com Shift se precisar fugir!", NULL, NULL } },
    [NPC_GUARD] = { "guarda", "Guarda Rui", 6, ROLE_TALK, 0, false,
        { "A floresta é perigosa. Ataque com J, use magia com K e beba uma poção com Q.",
          "Abra o inventário com I para equipar armas e armaduras.", NULL } },
    [NPC_CHILD] = { "crianca", "Pedrinho", 7, ROLE_TALK, 0, true,
        { "Dizem que um Rei Sombrio vive no castelo depois da floresta!",
          "Quando eu crescer, quero ser um herói igual a você!", NULL } },
    [NPC_GHOST] = { "espirito", "Espírito do Rei Aldric", 8, ROLE_TALK, 0, false,
        { "Eu fui o último rei de Eldoria... O Rei Sombrio roubou meu trono e minha luz.",
          "Na sala a oeste repousa a Lâmina de Eldoria. Que ela seja sua.",
          "O Rei Sombrio espera na sala do trono, ao norte. Derrote-o e liberte o reino!" } },
};

const NpcDef *npc_def(NpcType type)
{
    if ((int)type < 0 || type >= NPC_TYPE_COUNT) {
        return &s_npcs[0];
    }
    return &s_npcs[type];
}

NpcType npc_type_from_key(const char *key)
{
    for (int i = 0; i < NPC_TYPE_COUNT; i++) {
        if (strcmp(s_npcs[i].key, key) == 0) {
            return (NpcType)i;
        }
    }
    return NPC_NONE;
}

void npc_spawn(Npc *npc, NpcType type, int tile_x, int tile_y)
{
    SDL_memset(npc, 0, sizeof *npc);
    npc->active = true;
    npc->type = type;
    npc->x = npc->prev_x = npc->home_x = (float)(tile_x * TILE_SIZE + (TILE_SIZE - NPC_HITBOX_W) / 2);
    npc->y = npc->prev_y = npc->home_y = (float)(tile_y * TILE_SIZE + TILE_SIZE - NPC_HITBOX_H - 1);
    npc->dir = DIR_DOWN;
    npc->move_timer = rand_float(1.0f, 3.0f);
}

void npc_face(Npc *npc, float target_x, float target_y)
{
    float cx = npc->x + NPC_HITBOX_W / 2.0f;
    float cy = npc->y + NPC_HITBOX_H / 2.0f;
    npc->dir = dir_from_vector(target_x - cx, target_y - cy);
}

void npc_update(Npc *npc, CollisionFn collide, void *ctx, float dt)
{
    npc->prev_x = npc->x;
    npc->prev_y = npc->y;

    if (!npc_def(npc->type)->wanders) {
        npc->moving = false;
        return;
    }

    npc->move_timer -= dt;
    if (npc->move_timer <= 0.0f) {
        if (npc->moving) {
            npc->moving = false;
            npc->move_timer = rand_float(1.0f, 3.0f);
        } else {
            /* escolhe uma direcao; volta para casa se estiver longe */
            float dx = npc->home_x - npc->x, dy = npc->home_y - npc->y;
            Direction d = (fabsf(dx) + fabsf(dy) > NPC_WANDER_RADIUS)
                              ? dir_from_vector(dx, dy)
                              : (Direction)rand_int(0, DIR_COUNT - 1);
            npc->dir = d;
            npc->vx = dir_dx(d) * NPC_WALK_SPEED;
            npc->vy = dir_dy(d) * NPC_WALK_SPEED;
            npc->moving = true;
            npc->move_timer = rand_float(0.6f, 1.6f);
        }
    }

    if (npc->moving) {
        float nx = npc->x + npc->vx * dt;
        float ny = npc->y + npc->vy * dt;
        if (collide(ctx, nx, ny, NPC_HITBOX_W, NPC_HITBOX_H)) {
            npc->moving = false;
            npc->move_timer = rand_float(0.5f, 1.5f);
        } else {
            npc->x = nx;
            npc->y = ny;
        }
        npc->anim_timer += dt;
        if (npc->anim_timer >= 0.25f) {
            npc->anim_timer = 0.0f;
            npc->anim_frame = 1 - npc->anim_frame;
        }
    } else {
        npc->anim_frame = 0;
    }
}

NpcMarker npc_marker(const World *world, const Npc *npc)
{
    QuestId q = quest_for_npc(&world->quests, npc->type);
    if (q == QUEST_NONE) {
        return MARKER_NONE;
    }
    if (world->quests.status[q] == QUEST_NOT_STARTED) {
        return MARKER_QUEST_AVAILABLE;
    }
    return quest_goal_reached(&world->quests, q, &world->inventory) ? MARKER_QUEST_READY : MARKER_NONE;
}

void npc_interact(World *world, Npc *npc)
{
    const NpcDef *def = npc_def(npc->type);
    Dialog *d = &world->dialog;
    npc_face(npc, player_center_x(&world->player), world->player.y);
    npc->moving = false;

    dialog_begin(d, def->name);

    /* 1) missoes tem prioridade */
    QuestId q = quest_for_npc(&world->quests, npc->type);
    if (q != QUEST_NONE) {
        const QuestDef *qd = quest_def(q);
        QuestStatus status = world->quests.status[q];
        if (status == QUEST_NOT_STARTED) {
            dialog_add_line(d, "%s", qd->offer_text);
            dialog_add_line(d, "Missão: %s. Aceita?", qd->title);
            dialog_set_choice(d, "Aceitar", "Recusar");
            dialog_set_action(d, DLG_ACTION_ACCEPT_QUEST, q);
            return;
        }
        if (quest_goal_reached(&world->quests, q, &world->inventory)) {
            dialog_add_line(d, "%s", qd->complete_text);
            dialog_set_action(d, DLG_ACTION_COMPLETE_QUEST, q);
            return;
        }
        dialog_add_line(d, qd->progress_text,
                        quest_progress(&world->quests, q, &world->inventory), qd->amount);
        return;
    }

    /* 2) funcao do NPC */
    for (int i = 0; i < NPC_MAX_LINES && def->lines[i] != NULL; i++) {
        dialog_add_line(d, "%s", def->lines[i]);
    }
    if (def->role == ROLE_SHOP) {
        dialog_set_action(d, DLG_ACTION_OPEN_SHOP, def->shop);
    } else if (def->role == ROLE_HEALER) {
        dialog_set_action(d, DLG_ACTION_HEAL, 0);
    }
}

void npc_render(const Npc *npc, int cam_x, int cam_y, float alpha, NpcMarker marker, float time)
{
    const NpcDef *def = npc_def(npc->type);
    float x = lerpf(npc->prev_x, npc->x, alpha);
    float y = lerpf(npc->prev_y, npc->y, alpha);
    int dx = (int)floorf(x) - (NPC_SPRITE_W - NPC_HITBOX_W) / 2 - cam_x;
    int dy = (int)floorf(y) + NPC_HITBOX_H - NPC_SPRITE_H - cam_y;

    render_sprite(TEX_EFFECTS, 8 * 16, 16, 16, 16, dx, dy + NPC_SPRITE_H - 10, SDL_FLIP_NONE);

    /* colunas: (direcao * 2) + quadro */
    int col = (int)npc->dir * 2 + npc->anim_frame;
    int bob = (npc->type == NPC_GHOST) ? (int)(sinf(time * 3.0f) * 2.0f) : 0;
    render_sprite(TEX_NPCS, col * NPC_SPRITE_W, def->sprite_row * NPC_SPRITE_H,
                  NPC_SPRITE_W, NPC_SPRITE_H, dx, dy + bob, SDL_FLIP_NONE);

    if (marker != MARKER_NONE) {
        int my = dy - 12 + (int)(sinf(time * 4.0f) * 2.0f);
        const char *symbol = marker == MARKER_QUEST_AVAILABLE ? "!" : "?";
        text_draw_shadow(FONT_BOLD, symbol, dx + NPC_SPRITE_W / 2, my, COLOR_GOLD, ALIGN_CENTER);
    }
}

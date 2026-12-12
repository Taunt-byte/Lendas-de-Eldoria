#include "save.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "paths.h"

#define SAVE_MAGIC   "eldoria_save"

/* Cache dos resumos: as telas de menu consultam os slots a cada frame */
static SaveInfo s_peek_cache[SAVE_SLOTS];
static bool     s_peek_valid[SAVE_SLOTS];
#define SAVE_VERSION 1

/* Dados lidos do arquivo antes de serem aplicados ao World:
   se o arquivo estiver corrompido, a partida atual nao e alterada. */
typedef struct SaveData {
    MapId     map;
    float     x, y;
    Direction dir;
    int       level, xp, hp, mp, gold;
    int       base_max_hp, base_max_mp, base_atk, base_def;
    double    play_time;
    Inventory inventory;
    Equipment equipment;
    QuestLog  quests;
    Uint8     flags[MAX_FLAGS];
} SaveData;

static bool slot_path(int slot, char *out, size_t size)
{
    char rel[64];
    SDL_snprintf(rel, sizeof rel, "saves/slot%d.sav", slot + 1);
    return paths_build(out, size, rel);
}

bool save_write(const World *w, int slot)
{
    if (slot < 0 || slot >= SAVE_SLOTS) return false;
    paths_ensure_dir("saves");
    char path[512];
    if (!slot_path(slot, path, sizeof path)) return false;

    FILE *f = fopen(path, "w");
    if (f == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Nao foi possivel gravar %s", path);
        return false;
    }
    const Player *p = &w->player;

    fprintf(f, "%s %d\n", SAVE_MAGIC, SAVE_VERSION);
    fprintf(f, "timestamp %lld\n", (long long)time(NULL));
    fprintf(f, "mapname %s\n", w->map.name);
    fprintf(f, "map %s\n", map_key(w->map.id));
    fprintf(f, "pos %.2f %.2f %s\n", p->x, p->y, dir_name(p->dir));
    fprintf(f, "player %d %d %d %d %d %d %d %d %d\n", p->level, p->xp, p->hp, p->mp, p->gold,
            p->base_max_hp, p->base_max_mp, p->base_atk, p->base_def);
    fprintf(f, "time %.2f\n", w->play_time);

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        const ItemStack *s = &w->inventory.slots[i];
        if (s->item != ITEM_NONE) {
            fprintf(f, "item %d %s %d\n", i, item_def(s->item)->key, s->quantity);
        }
    }
    for (int i = 0; i < EQUIP_COUNT; i++) {
        if (w->equipment.slots[i] != ITEM_NONE) {
            fprintf(f, "equip %d %s\n", i, item_def(w->equipment.slots[i])->key);
        }
    }
    for (int i = 0; i < QUEST_COUNT; i++) {
        fprintf(f, "quest %s %d %d\n", quest_def((QuestId)i)->key,
                (int)w->quests.status[i], w->quests.progress[i]);
    }
    fprintf(f, "flags ");
    for (int i = 0; i < MAX_FLAGS; i++) {
        fputc(w->flags[i] ? '1' : '0', f);
    }
    fputc('\n', f);

    bool ok = !ferror(f);
    fclose(f);
    s_peek_valid[slot] = false;
    SDL_Log("Jogo salvo no slot %d", slot + 1);
    return ok;
}

/* Le o arquivo; se 'data' for NULL so preenche 'info'. */
static bool parse_file(int slot, SaveData *data, SaveInfo *info)
{
    if (data != NULL) {
        SDL_memset(data, 0, sizeof *data);
        inventory_clear(&data->inventory);
        equipment_clear(&data->equipment);
        quest_log_clear(&data->quests);
        data->map = MAP_VILLAGE;
    }
    if (info != NULL) {
        SDL_memset(info, 0, sizeof *info);
    }

    char path[512];
    if (!slot_path(slot, path, sizeof path)) return false;
    FILE *f = fopen(path, "r");
    if (f == NULL) return false;

    char line[512];
    bool valid = false;
    bool has_map = false;

    while (fgets(line, sizeof line, f) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        char key[32] = "";
        int consumed = 0;
        if (sscanf(line, "%31s%n", key, &consumed) != 1) continue;
        const char *rest = line + consumed;
        while (*rest == ' ') rest++;

        if (strcmp(key, SAVE_MAGIC) == 0) {
            valid = SDL_atoi(rest) >= 1;
        } else if (strcmp(key, "timestamp") == 0) {
            if (info) info->timestamp = SDL_strtoll(rest, NULL, 10);
        } else if (strcmp(key, "mapname") == 0) {
            if (info) SDL_strlcpy(info->map_name, rest, sizeof info->map_name);
        } else if (strcmp(key, "map") == 0) {
            MapId m = map_id_from_key(rest);
            if (m != MAP_COUNT) {
                has_map = true;
                if (data) data->map = m;
            }
        } else if (strcmp(key, "pos") == 0 && data) {
            char dir[16] = "down";
            sscanf(rest, "%f %f %15s", &data->x, &data->y, dir);
            data->dir = dir_from_name(dir);
        } else if (strcmp(key, "player") == 0) {
            int v[9] = { 1, 0, 1, 0, 0, 60, 20, 6, 2 };
            sscanf(rest, "%d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4],
                   &v[5], &v[6], &v[7], &v[8]);
            if (info) {
                info->level = v[0];
                info->gold = v[4];
            }
            if (data) {
                data->level = v[0]; data->xp = v[1]; data->hp = v[2]; data->mp = v[3];
                data->gold = v[4]; data->base_max_hp = v[5]; data->base_max_mp = v[6];
                data->base_atk = v[7]; data->base_def = v[8];
            }
        } else if (strcmp(key, "time") == 0) {
            double t = SDL_strtod(rest, NULL);
            if (info) info->play_time = t;
            if (data) data->play_time = t;
        } else if (strcmp(key, "item") == 0 && data) {
            int slot_index = 0, qty = 0;
            char item_key[32] = "";
            if (sscanf(rest, "%d %31s %d", &slot_index, item_key, &qty) == 3 &&
                slot_index >= 0 && slot_index < INVENTORY_SIZE) {
                ItemId item = item_from_key(item_key);
                if (item != ITEM_NONE && qty > 0) {
                    data->inventory.slots[slot_index].item = item;
                    data->inventory.slots[slot_index].quantity = qty;
                }
            }
        } else if (strcmp(key, "equip") == 0 && data) {
            int eq_slot = 0;
            char item_key[32] = "";
            if (sscanf(rest, "%d %31s", &eq_slot, item_key) == 2 && eq_slot >= 0 && eq_slot < EQUIP_COUNT) {
                ItemId item = item_from_key(item_key);
                if (equipment_slot_for(item) == (EquipSlot)eq_slot) {
                    data->equipment.slots[eq_slot] = item;
                }
            }
        } else if (strcmp(key, "quest") == 0 && data) {
            char quest_key[32] = "";
            int status = 0, progress = 0;
            if (sscanf(rest, "%31s %d %d", quest_key, &status, &progress) == 3) {
                QuestId q = quest_from_key(quest_key);
                if (q != QUEST_NONE) {
                    data->quests.status[q] = (QuestStatus)clampi(status, QUEST_NOT_STARTED, QUEST_DONE);
                    data->quests.progress[q] = progress;
                }
            }
        } else if (strcmp(key, "flags") == 0 && data) {
            for (int i = 0; i < MAX_FLAGS && rest[i] != '\0'; i++) {
                data->flags[i] = rest[i] == '1';
            }
        }
    }
    fclose(f);

    valid = valid && has_map;
    if (info) info->exists = valid;
    return valid;
}

bool save_peek(int slot, SaveInfo *info)
{
    if (slot < 0 || slot >= SAVE_SLOTS) return false;
    if (!s_peek_valid[slot]) {
        parse_file(slot, NULL, &s_peek_cache[slot]);
        s_peek_valid[slot] = true;
    }
    *info = s_peek_cache[slot];
    return info->exists;
}

bool save_read(World *w, int slot)
{
    if (slot < 0 || slot >= SAVE_SLOTS) return false;
    static SaveData data;   /* static: evita estourar a pilha */
    if (!parse_file(slot, &data, NULL)) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Save do slot %d invalido ou inexistente", slot + 1);
        return false;
    }

    SDL_memset(w, 0, sizeof *w);
    player_init(&w->player);
    Player *p = &w->player;
    p->level = clampi(data.level, 1, 99);
    p->xp = SDL_max(0, data.xp);
    p->gold = SDL_max(0, data.gold);
    p->base_max_hp = SDL_max(1, data.base_max_hp);
    p->base_max_mp = SDL_max(0, data.base_max_mp);
    p->base_atk = SDL_max(1, data.base_atk);
    p->base_def = SDL_max(0, data.base_def);
    p->hp = data.hp;
    p->mp = data.mp;

    w->inventory = data.inventory;
    w->equipment = data.equipment;
    w->quests = data.quests;
    SDL_memcpy(w->flags, data.flags, sizeof w->flags);
    w->play_time = data.play_time;

    world_refresh_stats(w);
    if (p->hp <= 0) p->hp = p->max_hp;

    world_enter_map(w, data.map, data.x, data.y, data.dir);
    /* posicao invalida (mapa alterado)? volta ao inicio do mapa */
    if (world_collides(w, p->x, p->y, PLAYER_HITBOX_W, PLAYER_HITBOX_H)) {
        world_enter_map_tile(w, data.map, w->map.start_x, w->map.start_y, DIR_DOWN);
    }
    SDL_Log("Jogo carregado do slot %d", slot + 1);
    return true;
}

int save_latest_slot(void)
{
    int best = -1;
    long long best_time = -1;
    for (int i = 0; i < SAVE_SLOTS; i++) {
        SaveInfo info;
        if (save_peek(i, &info) && info.timestamp > best_time) {
            best_time = info.timestamp;
            best = i;
        }
    }
    return best;
}

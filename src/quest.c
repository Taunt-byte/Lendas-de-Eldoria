#include "quest.h"

#include <string.h>

static const QuestDef s_quests[QUEST_COUNT] = {
    [QUEST_SLIMES] = {
        "gosmas", "Praga de Gosmas", "Derrote gosmas na Floresta Sombria",
        NPC_FARMER, QUEST_NONE, QUEST_NONE,
        QUEST_KILL, ENEMY_SLIME, 5,
        40, 35, ITEM_HERB, 3,
        "Gosmas estão devorando minhas plantações! Elas vêm da Floresta Sombria, "
        "a leste da vila. Você pode derrotar cinco delas?",
        "Ainda tem gosma pulando por aí... Já foram %d de %d.",
        "Você conseguiu! Minhas plantações agradecem. Leve estas ervas e algumas moedas."
    },
    [QUEST_PELTS] = {
        "peles", "Peles de Lobo", "Traga peles de lobo para a caçadora",
        NPC_HUNTER, QUEST_NONE, QUEST_NONE,
        QUEST_COLLECT, ITEM_WOLF_PELT, 3,
        60, 60, ITEM_WOOD_SHIELD, 1,
        "O inverno está chegando e preciso de peles. Os lobos rondam a parte leste "
        "da floresta. Traga-me três peles de lobo?",
        "Você tem %d de %d peles. Os lobos ficam além do rio.",
        "Peles perfeitas! Tome este escudo, ele já me salvou muitas vezes."
    },
    [QUEST_BATS] = {
        "morcegos", "Asas na Escuridão", "Derrote morcegos na Caverna Cristalina",
        NPC_GUARD, QUEST_SLIMES, QUEST_NONE,
        QUEST_KILL, ENEMY_BAT, 6,
        100, 90, ITEM_ETHER, 2,
        "Bom trabalho com as gosmas. Mas há algo pior: morcegos saem da Caverna "
        "Cristalina, ao norte da floresta, e atacam viajantes. Derrote seis deles.",
        "A caverna fica ao norte da floresta. Morcegos derrotados: %d de %d.",
        "A estrada está mais segura graças a você. Aceite estes éteres da guarda."
    },
    [QUEST_CRYSTAL] = {
        "cristal", "O Cristal de Eldoria", "Encontre o Cristal na Caverna Cristalina",
        NPC_ELDER, QUEST_NONE, QUEST_DARK_KING,
        QUEST_COLLECT, ITEM_CRYSTAL, 1,
        150, 150, ITEM_POWER_RING, 1,
        "Jovem, ouça. Um Rei Sombrio tomou o castelo a leste e uma barreira mágica "
        "o protege. Só o Cristal de Eldoria pode rompê-la. Ele está nas profundezas "
        "da Caverna Cristalina, ao norte da floresta. Você o trará para mim?",
        "O cristal repousa no salão mais profundo da caverna. (%d/%d)",
        "O Cristal de Eldoria! Com ele abençoo seu caminho: a barreira não o deterá. "
        "Leve este anel. Agora vá ao Castelo Sombrio e derrote o Rei Sombrio!"
    },
    [QUEST_DARK_KING] = {
        "rei", "A Lenda de Eldoria", "Derrote o Rei Sombrio no castelo",
        NPC_ELDER, QUEST_CRYSTAL, QUEST_NONE,
        QUEST_KILL, ENEMY_DARK_KING, 1,
        500, 300, ITEM_NONE, 0,
        "O destino de Eldoria está em suas mãos.",
        "O castelo fica no extremo leste da floresta. Derrote o Rei Sombrio!",
        "Você conseguiu! A luz volta a brilhar sobre Eldoria. "
        "Seu nome será lembrado em todas as lendas!"
    },
};

const QuestDef *quest_def(QuestId id)
{
    if ((int)id < 0 || id >= QUEST_COUNT) {
        return &s_quests[0];
    }
    return &s_quests[id];
}

QuestId quest_from_key(const char *key)
{
    for (int i = 0; i < QUEST_COUNT; i++) {
        if (strcmp(s_quests[i].key, key) == 0) {
            return (QuestId)i;
        }
    }
    return QUEST_NONE;
}

void quest_log_clear(QuestLog *log)
{
    for (int i = 0; i < QUEST_COUNT; i++) {
        log->status[i] = QUEST_NOT_STARTED;
        log->progress[i] = 0;
    }
}

bool quest_available(const QuestLog *log, QuestId id)
{
    if ((int)id < 0 || id >= QUEST_COUNT || log->status[id] != QUEST_NOT_STARTED) {
        return false;
    }
    QuestId pre = s_quests[id].prerequisite;
    return pre == QUEST_NONE || log->status[pre] == QUEST_DONE;
}

void quest_accept(QuestLog *log, QuestId id)
{
    if ((int)id < 0 || id >= QUEST_COUNT) return;
    log->status[id] = QUEST_ACTIVE;
    log->progress[id] = 0;
}

int quest_progress(const QuestLog *log, QuestId id, const Inventory *inv)
{
    if ((int)id < 0 || id >= QUEST_COUNT) return 0;
    const QuestDef *q = &s_quests[id];
    int value = q->type == QUEST_COLLECT ? inventory_count(inv, (ItemId)q->target)
                                         : log->progress[id];
    return clampi(value, 0, q->amount);
}

bool quest_goal_reached(const QuestLog *log, QuestId id, const Inventory *inv)
{
    if ((int)id < 0 || id >= QUEST_COUNT || log->status[id] != QUEST_ACTIVE) {
        return false;
    }
    return quest_progress(log, id, inv) >= s_quests[id].amount;
}

QuestId quest_on_enemy_killed(QuestLog *log, EnemyType type)
{
    QuestId reached = QUEST_NONE;
    for (int i = 0; i < QUEST_COUNT; i++) {
        const QuestDef *q = &s_quests[i];
        if (log->status[i] == QUEST_ACTIVE && q->type == QUEST_KILL && q->target == (int)type &&
            log->progress[i] < q->amount) {
            log->progress[i]++;
            if (log->progress[i] >= q->amount) {
                reached = (QuestId)i;
            }
        }
    }
    return reached;
}

QuestId quest_for_npc(const QuestLog *log, NpcType npc)
{
    /* Prioridade: missao ativa deste NPC; depois a primeira disponivel */
    for (int i = 0; i < QUEST_COUNT; i++) {
        if (s_quests[i].giver == npc && log->status[i] == QUEST_ACTIVE) {
            return (QuestId)i;
        }
    }
    for (int i = 0; i < QUEST_COUNT; i++) {
        if (s_quests[i].giver == npc && quest_available(log, (QuestId)i)) {
            return (QuestId)i;
        }
    }
    return QUEST_NONE;
}

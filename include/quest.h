#ifndef ELDORIA_QUEST_H
#define ELDORIA_QUEST_H

#include "enemies.h"
#include "inventory.h"
#include "npc.h"

/*
 * Modulo Quest
 * Missoes de dois tipos:
 *  - QUEST_KILL   : derrotar N inimigos de um tipo (contador proprio)
 *  - QUEST_COLLECT: ter N itens na mochila (removidos ao entregar)
 * Cada missao tem um NPC que a oferece e recebe, um pre-requisito
 * opcional e pode ativar automaticamente a proxima missao da historia.
 */

typedef enum QuestId {
    QUEST_NONE = -1,
    QUEST_SLIMES = 0,
    QUEST_PELTS,
    QUEST_BATS,
    QUEST_CRYSTAL,
    QUEST_DARK_KING,
    QUEST_COUNT
} QuestId;

typedef enum QuestType {
    QUEST_KILL = 0,
    QUEST_COLLECT
} QuestType;

typedef enum QuestStatus {
    QUEST_NOT_STARTED = 0,
    QUEST_ACTIVE,
    QUEST_DONE
} QuestStatus;

typedef struct QuestDef {
    const char *key;
    const char *title;
    const char *objective;      /* "Derrote 5 gosmas" */
    NpcType     giver;
    QuestId     prerequisite;
    QuestId     next_auto;      /* ativada automaticamente ao concluir */
    QuestType   type;
    int         target;         /* EnemyType ou ItemId */
    int         amount;
    int         reward_gold;
    int         reward_xp;
    ItemId      reward_item;
    int         reward_qty;
    const char *offer_text;
    const char *progress_text;
    const char *complete_text;
} QuestDef;

typedef struct QuestLog {
    QuestStatus status[QUEST_COUNT];
    int         progress[QUEST_COUNT];
} QuestLog;

const QuestDef *quest_def(QuestId id);
QuestId quest_from_key(const char *key);

void quest_log_clear(QuestLog *log);

bool quest_available(const QuestLog *log, QuestId id);   /* pode ser oferecida */
void quest_accept(QuestLog *log, QuestId id);

/* Progresso atual (contador ou itens na mochila), limitado ao objetivo. */
int  quest_progress(const QuestLog *log, QuestId id, const Inventory *inv);
bool quest_goal_reached(const QuestLog *log, QuestId id, const Inventory *inv);

/* Conta uma morte; retorna a missao que acabou de atingir o objetivo ou QUEST_NONE. */
QuestId quest_on_enemy_killed(QuestLog *log, EnemyType type);

/* Missao que este NPC deve tratar agora (ativa ou disponivel) */
QuestId quest_for_npc(const QuestLog *log, NpcType npc);

#endif /* ELDORIA_QUEST_H */

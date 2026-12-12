#ifndef ELDORIA_SAVE_H
#define ELDORIA_SAVE_H

#include "world.h"

/*
 * Modulo Save
 * Grava e carrega partidas em saves/slotN.sav (texto legivel).
 * Itens, missoes e mapas sao salvos pela CHAVE ("pocao", "gosmas"),
 * entao adicionar itens novos no futuro nao corrompe saves antigos.
 */

#define SAVE_SLOTS 3

typedef struct SaveInfo {
    bool      exists;
    int       level;
    int       gold;
    char      map_name[MAP_NAME_LEN];
    double    play_time;
    long long timestamp;
} SaveInfo;

bool save_write(const World *w, int slot);
bool save_read(World *w, int slot);

/* Le apenas o resumo (para a tela de slots). */
bool save_peek(int slot, SaveInfo *info);

/* Slot salvo mais recentemente, ou -1. */
int save_latest_slot(void);

#endif /* ELDORIA_SAVE_H */

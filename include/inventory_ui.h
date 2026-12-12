#ifndef ELDORIA_INVENTORY_UI_H
#define ELDORIA_INVENTORY_UI_H

#include "world.h"

/*
 * Modulo InventoryUI
 * Tela do menu do personagem com quatro abas:
 * Itens (usar/equipar), Equipamento (remover), Status e Missoes.
 */

typedef enum InventoryTab {
    INV_TAB_ITEMS = 0,
    INV_TAB_EQUIPMENT,
    INV_TAB_STATUS,
    INV_TAB_QUESTS,
    INV_TAB_COUNT
} InventoryTab;

typedef struct InventoryUI {
    InventoryTab tab;
    int cursor;
    int scroll;
} InventoryUI;

void inventory_ui_open(InventoryUI *ui);

/* Retorna true quando a tela foi fechada. */
bool inventory_ui_update(InventoryUI *ui, World *w);

void inventory_ui_render(const InventoryUI *ui, const World *w);

#endif /* ELDORIA_INVENTORY_UI_H */

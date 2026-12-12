#ifndef ELDORIA_INVENTORY_H
#define ELDORIA_INVENTORY_H

#include "items.h"

/*
 * Modulo Inventory
 * Mochila de tamanho fixo com pilhas de itens.
 * Nao conhece o jogador: usar um item e responsabilidade de quem chama
 * (o World aplica cura, o Equipment equipa etc.).
 */

#define INVENTORY_SIZE 24

typedef struct ItemStack {
    ItemId item;
    int    quantity;
} ItemStack;

typedef struct Inventory {
    ItemStack slots[INVENTORY_SIZE];
} Inventory;

void inventory_clear(Inventory *inv);

/* Adiciona; retorna quantos NAO couberam (0 = tudo guardado). */
int inventory_add(Inventory *inv, ItemId item, int quantity);

/* Quantos desse item cabem ainda. */
bool inventory_can_add(const Inventory *inv, ItemId item, int quantity);

/* Remove em qualquer slot; false se nao houver o suficiente. */
bool inventory_remove(Inventory *inv, ItemId item, int quantity);

/* Remove de um slot especifico. */
void inventory_remove_at(Inventory *inv, int slot, int quantity);

int inventory_count(const Inventory *inv, ItemId item);
int inventory_used_slots(const Inventory *inv);

/* Agrupa pilhas e remove buracos (consumiveis primeiro). */
void inventory_sort(Inventory *inv);

#endif /* ELDORIA_INVENTORY_H */

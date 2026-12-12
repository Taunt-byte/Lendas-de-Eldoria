#ifndef ELDORIA_EQUIPMENT_H
#define ELDORIA_EQUIPMENT_H

#include "inventory.h"

/*
 * Modulo Equipment
 * Quatro espacos (arma, armadura, escudo, acessorio). Equipar move o item
 * da mochila para o espaco e devolve o anterior para a mochila.
 * Os bonus sao somados pelo Player em player_recalc_stats().
 */

typedef enum EquipSlot {
    EQUIP_WEAPON = 0,
    EQUIP_ARMOR,
    EQUIP_SHIELD,
    EQUIP_ACCESSORY,
    EQUIP_COUNT,
    EQUIP_NONE = -1
} EquipSlot;

typedef struct Equipment {
    ItemId slots[EQUIP_COUNT];
} Equipment;

typedef struct StatBonus {
    int atk;
    int def;
    int max_hp;
    int max_mp;
} StatBonus;

void equipment_clear(Equipment *eq);

EquipSlot equipment_slot_for(ItemId item);
const char *equipment_slot_name(EquipSlot slot);

/* Equipa o item do slot da mochila. false se nao for equipavel. */
bool equipment_equip_from_inventory(Equipment *eq, Inventory *inv, int inv_slot);

/* Devolve o item para a mochila. false se a mochila estiver cheia. */
bool equipment_unequip(Equipment *eq, Inventory *inv, EquipSlot slot);

StatBonus equipment_bonus(const Equipment *eq);

/* Diferenca de ATQ/DEF se o item fosse equipado (para a interface). */
StatBonus equipment_preview(const Equipment *eq, ItemId item);

#endif /* ELDORIA_EQUIPMENT_H */

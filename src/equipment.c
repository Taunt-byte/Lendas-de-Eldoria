#include "equipment.h"

#include <string.h>

void equipment_clear(Equipment *eq)
{
    for (int i = 0; i < EQUIP_COUNT; i++) {
        eq->slots[i] = ITEM_NONE;
    }
}

EquipSlot equipment_slot_for(ItemId item)
{
    switch (item_def(item)->type) {
    case ITEM_TYPE_WEAPON:    return EQUIP_WEAPON;
    case ITEM_TYPE_ARMOR:     return EQUIP_ARMOR;
    case ITEM_TYPE_SHIELD:    return EQUIP_SHIELD;
    case ITEM_TYPE_ACCESSORY: return EQUIP_ACCESSORY;
    default:                  return EQUIP_NONE;
    }
}

const char *equipment_slot_name(EquipSlot slot)
{
    switch (slot) {
    case EQUIP_WEAPON:    return "Arma";
    case EQUIP_ARMOR:     return "Armadura";
    case EQUIP_SHIELD:    return "Escudo";
    case EQUIP_ACCESSORY: return "Acessório";
    default:              return "-";
    }
}

bool equipment_equip_from_inventory(Equipment *eq, Inventory *inv, int inv_slot)
{
    if (inv_slot < 0 || inv_slot >= INVENTORY_SIZE) return false;
    ItemId item = inv->slots[inv_slot].item;
    EquipSlot slot = equipment_slot_for(item);
    if (item == ITEM_NONE || slot == EQUIP_NONE) {
        return false;
    }
    ItemId previous = eq->slots[slot];
    inventory_remove_at(inv, inv_slot, 1);
    eq->slots[slot] = item;
    if (previous != ITEM_NONE) {
        /* o slot liberado acima garante espaco */
        inventory_add(inv, previous, 1);
    }
    return true;
}

bool equipment_unequip(Equipment *eq, Inventory *inv, EquipSlot slot)
{
    if ((int)slot < 0 || slot >= EQUIP_COUNT || eq->slots[slot] == ITEM_NONE) {
        return false;
    }
    if (!inventory_can_add(inv, eq->slots[slot], 1)) {
        return false;
    }
    inventory_add(inv, eq->slots[slot], 1);
    eq->slots[slot] = ITEM_NONE;
    return true;
}

StatBonus equipment_bonus(const Equipment *eq)
{
    StatBonus b;
    memset(&b, 0, sizeof b);
    for (int i = 0; i < EQUIP_COUNT; i++) {
        const ItemDef *d = item_def(eq->slots[i]);
        b.atk += d->atk;
        b.def += d->def;
        b.max_hp += d->max_hp;
        b.max_mp += d->max_mp;
    }
    return b;
}

StatBonus equipment_preview(const Equipment *eq, ItemId item)
{
    StatBonus diff;
    memset(&diff, 0, sizeof diff);
    EquipSlot slot = equipment_slot_for(item);
    if (slot == EQUIP_NONE) {
        return diff;
    }
    const ItemDef *now = item_def(eq->slots[slot]);
    const ItemDef *next = item_def(item);
    diff.atk = next->atk - now->atk;
    diff.def = next->def - now->def;
    diff.max_hp = next->max_hp - now->max_hp;
    diff.max_mp = next->max_mp - now->max_mp;
    return diff;
}

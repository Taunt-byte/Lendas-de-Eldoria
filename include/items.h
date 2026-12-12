#ifndef ELDORIA_ITEMS_H
#define ELDORIA_ITEMS_H

#include <stdbool.h>

/*
 * Modulo Items
 * Banco de dados constante com todos os itens do jogo.
 * Inventario, equipamento, lojas e baus guardam apenas o ItemId.
 */

typedef enum ItemType {
    ITEM_TYPE_CONSUMABLE = 0,
    ITEM_TYPE_WEAPON,
    ITEM_TYPE_ARMOR,
    ITEM_TYPE_SHIELD,
    ITEM_TYPE_ACCESSORY,
    ITEM_TYPE_MATERIAL,
    ITEM_TYPE_KEY
} ItemType;

typedef enum ItemId {
    ITEM_NONE = 0,
    ITEM_POTION,
    ITEM_HI_POTION,
    ITEM_ETHER,
    ITEM_HERB,
    ITEM_WOOD_SWORD,
    ITEM_IRON_SWORD,
    ITEM_STEEL_SWORD,
    ITEM_LEGEND_SWORD,
    ITEM_CLOTH_ARMOR,
    ITEM_LEATHER_ARMOR,
    ITEM_CHAIN_MAIL,
    ITEM_WOOD_SHIELD,
    ITEM_IRON_SHIELD,
    ITEM_POWER_RING,
    ITEM_MAGE_AMULET,
    ITEM_SLIME_GEL,
    ITEM_WOLF_PELT,
    ITEM_BAT_WING,
    ITEM_BONE,
    ITEM_CRYSTAL,
    ITEM_COUNT
} ItemId;

typedef struct ItemDef {
    const char *key;           /* usado em mapas e saves */
    const char *name;
    const char *description;
    ItemType    type;
    int         icon;          /* indice em items.png */
    int         price;         /* compra; venda = metade */
    int         heal_hp;
    int         heal_mp;
    int         atk;
    int         def;
    int         max_hp;
    int         max_mp;
    int         max_stack;
} ItemDef;

const ItemDef *item_def(ItemId id);
ItemId item_from_key(const char *key);   /* ITEM_NONE se nao existir */
const char *item_type_name(ItemType type);
bool item_is_equipment(ItemId id);
int item_sell_price(ItemId id);

#endif /* ELDORIA_ITEMS_H */

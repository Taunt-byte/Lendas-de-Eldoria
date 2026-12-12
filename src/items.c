#include "items.h"

#include <string.h>

/*            key               nome                    descricao
              tipo                 icone preco  hp   mp  atk def mhp mmp pilha */
static const ItemDef s_items[ITEM_COUNT] = {
    [ITEM_NONE] = { "nada", "-", "", ITEM_TYPE_MATERIAL, -1, 0, 0, 0, 0, 0, 0, 0, 0 },

    [ITEM_POTION] = { "pocao", "Poção", "Restaura 40 de vida.",
        ITEM_TYPE_CONSUMABLE, 0, 20, 40, 0, 0, 0, 0, 0, 20 },
    [ITEM_HI_POTION] = { "super_pocao", "Super Poção", "Restaura 120 de vida.",
        ITEM_TYPE_CONSUMABLE, 1, 60, 120, 0, 0, 0, 0, 0, 20 },
    [ITEM_ETHER] = { "eter", "Éter", "Restaura 30 de mana.",
        ITEM_TYPE_CONSUMABLE, 2, 45, 0, 30, 0, 0, 0, 0, 20 },
    [ITEM_HERB] = { "erva", "Erva Curativa", "Restaura 15 de vida e 5 de mana.",
        ITEM_TYPE_CONSUMABLE, 3, 8, 15, 5, 0, 0, 0, 0, 30 },

    [ITEM_WOOD_SWORD] = { "espada_madeira", "Espada de Madeira", "Treino de aprendiz. ATQ +2.",
        ITEM_TYPE_WEAPON, 4, 30, 0, 0, 2, 0, 0, 0, 1 },
    [ITEM_IRON_SWORD] = { "espada_ferro", "Espada de Ferro", "Lâmina confiável. ATQ +6.",
        ITEM_TYPE_WEAPON, 5, 150, 0, 0, 6, 0, 0, 0, 1 },
    [ITEM_STEEL_SWORD] = { "espada_aco", "Espada de Aço", "Forjada por Duran. ATQ +11.",
        ITEM_TYPE_WEAPON, 6, 420, 0, 0, 11, 0, 0, 0, 1 },
    [ITEM_LEGEND_SWORD] = { "lamina_eldoria", "Lâmina de Eldoria", "A espada dos heróis. ATQ +20, MANA +15.",
        ITEM_TYPE_WEAPON, 7, 2000, 0, 0, 20, 0, 0, 15, 1 },

    [ITEM_CLOTH_ARMOR] = { "roupa_simples", "Roupa Simples", "Tecido grosso. DEF +1.",
        ITEM_TYPE_ARMOR, 8, 20, 0, 0, 0, 1, 0, 0, 1 },
    [ITEM_LEATHER_ARMOR] = { "armadura_couro", "Armadura de Couro", "Leve e resistente. DEF +4, VIDA +10.",
        ITEM_TYPE_ARMOR, 9, 140, 0, 0, 0, 4, 10, 0, 1 },
    [ITEM_CHAIN_MAIL] = { "cota_malha", "Cota de Malha", "Anéis de aço. DEF +8, VIDA +25.",
        ITEM_TYPE_ARMOR, 10, 380, 0, 0, 0, 8, 25, 0, 1 },

    [ITEM_WOOD_SHIELD] = { "escudo_madeira", "Escudo de Madeira", "Melhor que nada. DEF +2.",
        ITEM_TYPE_SHIELD, 11, 60, 0, 0, 0, 2, 0, 0, 1 },
    [ITEM_IRON_SHIELD] = { "escudo_ferro", "Escudo de Ferro", "Pesado e firme. DEF +5.",
        ITEM_TYPE_SHIELD, 12, 260, 0, 0, 0, 5, 0, 0, 1 },

    [ITEM_POWER_RING] = { "anel_forca", "Anel da Força", "Brilha com fúria. ATQ +4.",
        ITEM_TYPE_ACCESSORY, 13, 300, 0, 0, 4, 0, 0, 0, 1 },
    [ITEM_MAGE_AMULET] = { "amuleto_mago", "Amuleto do Mago", "Amplia a magia. MANA +25, ATQ +2.",
        ITEM_TYPE_ACCESSORY, 14, 500, 0, 0, 2, 0, 0, 25, 1 },

    [ITEM_SLIME_GEL] = { "gel_gosma", "Gel de Gosma", "Pegajoso. Vale algumas moedas.",
        ITEM_TYPE_MATERIAL, 15, 6, 0, 0, 0, 0, 0, 0, 99 },
    [ITEM_WOLF_PELT] = { "pele_lobo", "Pele de Lobo", "Macia e quente. A caçadora procura.",
        ITEM_TYPE_MATERIAL, 16, 18, 0, 0, 0, 0, 0, 0, 99 },
    [ITEM_BAT_WING] = { "asa_morcego", "Asa de Morcego", "Usada em poções estranhas.",
        ITEM_TYPE_MATERIAL, 17, 12, 0, 0, 0, 0, 0, 0, 99 },
    [ITEM_BONE] = { "osso", "Osso Antigo", "Restos de um guerreiro esquecido.",
        ITEM_TYPE_MATERIAL, 18, 10, 0, 0, 0, 0, 0, 0, 99 },
    [ITEM_CRYSTAL] = { "cristal", "Cristal de Eldoria", "Pulsa com luz antiga. Pode romper barreiras.",
        ITEM_TYPE_KEY, 19, 0, 0, 0, 0, 0, 0, 0, 1 },
};

const ItemDef *item_def(ItemId id)
{
    if ((int)id < 0 || id >= ITEM_COUNT) {
        return &s_items[ITEM_NONE];
    }
    return &s_items[id];
}

ItemId item_from_key(const char *key)
{
    for (int i = 1; i < ITEM_COUNT; i++) {
        if (strcmp(s_items[i].key, key) == 0) {
            return (ItemId)i;
        }
    }
    return ITEM_NONE;
}

const char *item_type_name(ItemType type)
{
    switch (type) {
    case ITEM_TYPE_CONSUMABLE: return "Consumível";
    case ITEM_TYPE_WEAPON:     return "Arma";
    case ITEM_TYPE_ARMOR:      return "Armadura";
    case ITEM_TYPE_SHIELD:     return "Escudo";
    case ITEM_TYPE_ACCESSORY:  return "Acessório";
    case ITEM_TYPE_MATERIAL:   return "Material";
    case ITEM_TYPE_KEY:        return "Item-chave";
    }
    return "?";
}

bool item_is_equipment(ItemId id)
{
    ItemType t = item_def(id)->type;
    return id != ITEM_NONE &&
           (t == ITEM_TYPE_WEAPON || t == ITEM_TYPE_ARMOR ||
            t == ITEM_TYPE_SHIELD || t == ITEM_TYPE_ACCESSORY);
}

int item_sell_price(ItemId id)
{
    return item_def(id)->price / 2;
}

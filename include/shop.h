#ifndef ELDORIA_SHOP_H
#define ELDORIA_SHOP_H

#include "items.h"

/*
 * Modulo Shop
 * Lojas da vila: catalogo (dados) e a tela de compra/venda.
 * Comprar exige ouro e espaco na mochila; vender paga metade do preco.
 */

struct World;

typedef enum ShopId {
    SHOP_GENERAL = 0,
    SHOP_SMITH,
    SHOP_COUNT
} ShopId;

#define SHOP_MAX_ITEMS 10

typedef struct ShopDef {
    const char *name;
    ItemId      items[SHOP_MAX_ITEMS];
    int         count;
} ShopDef;

typedef enum ShopTab {
    SHOP_TAB_BUY = 0,
    SHOP_TAB_SELL
} ShopTab;

typedef struct ShopUI {
    bool    active;
    ShopId  shop;
    ShopTab tab;
    int     cursor;
    int     scroll;
} ShopUI;

const ShopDef *shop_def(ShopId id);

void shop_open(ShopUI *ui, ShopId id);

/* Processa a entrada; retorna true quando a loja foi fechada. */
bool shop_update(ShopUI *ui, struct World *world);

void shop_render(const ShopUI *ui, const struct World *world);

#endif /* ELDORIA_SHOP_H */

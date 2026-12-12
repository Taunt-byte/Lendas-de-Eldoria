#include "shop.h"

#include <stdio.h>

#include "audio.h"
#include "input.h"
#include "render.h"
#include "text.h"
#include "world.h"

#define PANEL_X   36
#define PANEL_Y   20
#define PANEL_W   408
#define PANEL_H   230
#define ROWS       8
#define ROW_H     18

static const ShopDef s_shops[SHOP_COUNT] = {
    [SHOP_GENERAL] = { "Loja da Lia",
        { ITEM_POTION, ITEM_HI_POTION, ITEM_ETHER, ITEM_HERB }, 4 },
    [SHOP_SMITH] = { "Forja do Duran",
        { ITEM_IRON_SWORD, ITEM_STEEL_SWORD, ITEM_LEATHER_ARMOR, ITEM_CHAIN_MAIL,
          ITEM_WOOD_SHIELD, ITEM_IRON_SHIELD, ITEM_POWER_RING }, 7 },
};

const ShopDef *shop_def(ShopId id)
{
    if ((int)id < 0 || id >= SHOP_COUNT) return &s_shops[0];
    return &s_shops[id];
}

void shop_open(ShopUI *ui, ShopId id)
{
    ui->active = true;
    ui->shop = id;
    ui->tab = SHOP_TAB_BUY;
    ui->cursor = 0;
    ui->scroll = 0;
}

/* Slots da mochila que podem ser vendidos */
static int build_sell_list(const World *w, int out[INVENTORY_SIZE])
{
    int count = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        ItemId item = w->inventory.slots[i].item;
        if (item != ITEM_NONE && item_def(item)->type != ITEM_TYPE_KEY && item_sell_price(item) > 0) {
            out[count++] = i;
        }
    }
    return count;
}

static int list_count(const ShopUI *ui, const World *w)
{
    int dummy[INVENTORY_SIZE];
    return ui->tab == SHOP_TAB_BUY ? shop_def(ui->shop)->count : build_sell_list(w, dummy);
}

static void buy(ShopUI *ui, World *w)
{
    ItemId item = shop_def(ui->shop)->items[ui->cursor];
    const ItemDef *def = item_def(item);
    if (w->player.gold < def->price) {
        audio_play_sfx(SFX_ERROR);
        world_toast(w, COLOR_RED, "Moedas insuficientes.");
        return;
    }
    if (!inventory_can_add(&w->inventory, item, 1)) {
        audio_play_sfx(SFX_ERROR);
        world_toast(w, COLOR_RED, "Sua mochila está cheia.");
        return;
    }
    w->player.gold -= def->price;
    inventory_add(&w->inventory, item, 1);
    audio_play_sfx(SFX_COIN);
    world_toast(w, COLOR_GREEN, "Comprou %s por %d moedas.", def->name, def->price);
}

static void sell(ShopUI *ui, World *w)
{
    int slots[INVENTORY_SIZE];
    int count = build_sell_list(w, slots);
    if (ui->cursor >= count) return;
    int slot = slots[ui->cursor];
    ItemId item = w->inventory.slots[slot].item;
    int price = item_sell_price(item);
    inventory_remove_at(&w->inventory, slot, 1);
    world_give_gold(w, price);
    audio_play_sfx(SFX_COIN);
    world_toast(w, COLOR_GOLD, "Vendeu %s por %d moedas.", item_def(item)->name, price);
}

bool shop_update(ShopUI *ui, World *w)
{
    if (input_pressed(ACTION_CANCEL) || input_pressed(ACTION_INVENTORY)) {
        audio_play_sfx(SFX_MENU_BACK);
        ui->active = false;
        return true;
    }
    if (input_nav(ACTION_LEFT) || input_nav(ACTION_RIGHT)) {
        ui->tab = ui->tab == SHOP_TAB_BUY ? SHOP_TAB_SELL : SHOP_TAB_BUY;
        ui->cursor = 0;
        ui->scroll = 0;
        audio_play_sfx(SFX_MENU_MOVE);
    }

    int count = list_count(ui, w);
    if (count > 0) {
        if (input_nav(ACTION_UP)) {
            ui->cursor = (ui->cursor + count - 1) % count;
            audio_play_sfx(SFX_MENU_MOVE);
        }
        if (input_nav(ACTION_DOWN)) {
            ui->cursor = (ui->cursor + 1) % count;
            audio_play_sfx(SFX_MENU_MOVE);
        }
        if (input_pressed(ACTION_CONFIRM) || input_pressed(ACTION_ATTACK)) {
            if (ui->tab == SHOP_TAB_BUY) buy(ui, w);
            else sell(ui, w);
        }
    }
    count = list_count(ui, w);
    ui->cursor = clampi(ui->cursor, 0, count > 0 ? count - 1 : 0);
    if (ui->cursor < ui->scroll) ui->scroll = ui->cursor;
    if (ui->cursor >= ui->scroll + ROWS) ui->scroll = ui->cursor - ROWS + 1;
    return false;
}

static void render_details(ItemId item, const World *w, int x, int y, int width, bool selling)
{
    const ItemDef *def = item_def(item);
    render_item_icon(def->icon, x, y);
    text_draw(FONT_BOLD, def->name, x + 20, y + 1, COLOR_GOLD, ALIGN_LEFT);
    text_draw(FONT_SMALL, item_type_name(def->type), x + 20, y + 11, COLOR_GRAY, ALIGN_LEFT);
    int h = text_draw_wrapped(FONT_SMALL, def->description, x, y + 26, width, COLOR_WHITE, -1);

    int line = y + 32 + h;
    if (item_is_equipment(item)) {
        StatBonus diff = equipment_preview(&w->equipment, item);
        char buf[64];
        SDL_snprintf(buf, sizeof buf, "ATQ %+d   DEF %+d", diff.atk, diff.def);
        SDL_Color c = (diff.atk + diff.def) > 0 ? COLOR_GREEN : ((diff.atk + diff.def) < 0 ? COLOR_RED : COLOR_GRAY);
        text_draw(FONT_SMALL, "Comparado ao equipado:", x, line, COLOR_GRAY, ALIGN_LEFT);
        text_draw(FONT_NORMAL, buf, x, line + 10, c, ALIGN_LEFT);
        line += 24;
    }
    char owned[48];
    SDL_snprintf(owned, sizeof owned, "Na mochila: %d", inventory_count(&w->inventory, item));
    text_draw(FONT_SMALL, owned, x, line, COLOR_GRAY, ALIGN_LEFT);

    char price[48];
    SDL_snprintf(price, sizeof price, selling ? "Venda: %d" : "Preço: %d",
                 selling ? item_sell_price(item) : def->price);
    render_ui_icon(ICON_COIN, x, line + 13);
    text_draw(FONT_NORMAL, price, x + 11, line + 12, COLOR_GOLD, ALIGN_LEFT);
}

void shop_render(const ShopUI *ui, const World *w)
{
    const ShopDef *shop = shop_def(ui->shop);
    render_fill(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, (SDL_Color){ 0, 0, 0, 120 });
    render_panel(PANEL_X, PANEL_Y, PANEL_W, PANEL_H);
    text_draw(FONT_BOLD, shop->name, PANEL_X + PANEL_W / 2, PANEL_Y + 7, COLOR_GOLD, ALIGN_CENTER);

    /* abas */
    const char *tabs[2] = { "Comprar", "Vender" };
    for (int i = 0; i < 2; i++) {
        int tx = PANEL_X + 12 + i * 70;
        if ((int)ui->tab == i) render_panel_highlight(tx, PANEL_Y + 22, 64, 14);
        text_draw(FONT_NORMAL, tabs[i], tx + 32, PANEL_Y + 24, (int)ui->tab == i ? COLOR_WHITE : COLOR_GRAY,
                  ALIGN_CENTER);
    }

    /* ouro */
    char gold[32];
    SDL_snprintf(gold, sizeof gold, "%d", w->player.gold);
    render_ui_icon(ICON_COIN, PANEL_X + PANEL_W - 70, PANEL_Y + 26);
    text_draw(FONT_NORMAL, gold, PANEL_X + PANEL_W - 58, PANEL_Y + 24, COLOR_GOLD, ALIGN_LEFT);

    int list_x = PANEL_X + 10, list_y = PANEL_Y + 42, list_w = 220;
    int sell_slots[INVENTORY_SIZE];
    int count = ui->tab == SHOP_TAB_BUY ? shop->count : build_sell_list(w, sell_slots);

    if (count == 0) {
        text_draw(FONT_NORMAL, "Nada para vender.", list_x + 8, list_y + 6, COLOR_GRAY, ALIGN_LEFT);
    }
    for (int row = 0; row < ROWS && ui->scroll + row < count; row++) {
        int idx = ui->scroll + row;
        ItemId item;
        int qty = 0;
        if (ui->tab == SHOP_TAB_BUY) {
            item = shop->items[idx];
        } else {
            item = w->inventory.slots[sell_slots[idx]].item;
            qty = w->inventory.slots[sell_slots[idx]].quantity;
        }
        const ItemDef *def = item_def(item);
        int ry = list_y + row * ROW_H;
        if (idx == ui->cursor) render_panel_highlight(list_x, ry, list_w, ROW_H - 1);
        render_item_icon(def->icon, list_x + 2, ry);
        char label[64];
        if (qty > 1) SDL_snprintf(label, sizeof label, "%s x%d", def->name, qty);
        else SDL_snprintf(label, sizeof label, "%s", def->name);
        bool affordable = ui->tab == SHOP_TAB_SELL || w->player.gold >= def->price;
        text_draw(FONT_NORMAL, label, list_x + 22, ry + 4, affordable ? COLOR_WHITE : COLOR_GRAY, ALIGN_LEFT);
        char price[16];
        SDL_snprintf(price, sizeof price, "%d", ui->tab == SHOP_TAB_BUY ? def->price : item_sell_price(item));
        text_draw(FONT_NORMAL, price, list_x + list_w - 6, ry + 4, affordable ? COLOR_GOLD : COLOR_RED, ALIGN_RIGHT);
    }

    /* detalhes do item selecionado */
    int dx = PANEL_X + 244, dy = PANEL_Y + 44;
    render_outline(dx - 6, dy - 4, PANEL_W - 248, 150, (SDL_Color){ 70, 58, 110, 255 });
    if (count > 0) {
        ItemId sel = ui->tab == SHOP_TAB_BUY ? shop->items[ui->cursor]
                                             : w->inventory.slots[sell_slots[ui->cursor]].item;
        render_details(sel, w, dx, dy, PANEL_W - 260, ui->tab == SHOP_TAB_SELL);
    }

    /* ultima mensagem */
    if (w->toasts[0].time > 0.0f) {
        text_draw(FONT_SMALL, w->toasts[0].text, PANEL_X + PANEL_W / 2, PANEL_Y + PANEL_H - 30,
                  w->toasts[0].color, ALIGN_CENTER);
    }
    text_draw(FONT_SMALL, "Setas: navegar/trocar aba   Enter/E: confirmar   Esc: sair",
              PANEL_X + PANEL_W / 2, PANEL_Y + PANEL_H - 16, COLOR_GRAY, ALIGN_CENTER);
}

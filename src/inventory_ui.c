#include "inventory_ui.h"

#include <stdio.h>

#include "audio.h"
#include "input.h"
#include "render.h"
#include "text.h"

#define PANEL_X  30
#define PANEL_Y  16
#define PANEL_W  420
#define PANEL_H  238
#define ROWS      9
#define ROW_H    18

static const char *const s_tab_names[INV_TAB_COUNT] = { "Itens", "Equipamento", "Status", "Missões" };

void inventory_ui_open(InventoryUI *ui)
{
    ui->tab = INV_TAB_ITEMS;
    ui->cursor = 0;
    ui->scroll = 0;
}

static int tab_count(const InventoryUI *ui, const World *w)
{
    switch (ui->tab) {
    case INV_TAB_ITEMS:     return INVENTORY_SIZE;
    case INV_TAB_EQUIPMENT: return EQUIP_COUNT;
    case INV_TAB_QUESTS: {
        int n = 0;
        for (int i = 0; i < QUEST_COUNT; i++) {
            if (w->quests.status[i] != QUEST_NOT_STARTED) n++;
        }
        return n;
    }
    default: return 0;
    }
}

bool inventory_ui_update(InventoryUI *ui, World *w)
{
    if (input_pressed(ACTION_CANCEL) || input_pressed(ACTION_INVENTORY)) {
        audio_play_sfx(SFX_MENU_BACK);
        return true;
    }
    if (input_nav(ACTION_LEFT)) {
        ui->tab = (InventoryTab)((ui->tab + INV_TAB_COUNT - 1) % INV_TAB_COUNT);
        ui->cursor = ui->scroll = 0;
        audio_play_sfx(SFX_MENU_MOVE);
    }
    if (input_nav(ACTION_RIGHT)) {
        ui->tab = (InventoryTab)((ui->tab + 1) % INV_TAB_COUNT);
        ui->cursor = ui->scroll = 0;
        audio_play_sfx(SFX_MENU_MOVE);
    }

    int count = tab_count(ui, w);
    if (count > 0) {
        if (input_nav(ACTION_UP)) {
            ui->cursor = (ui->cursor + count - 1) % count;
            audio_play_sfx(SFX_MENU_MOVE);
        }
        if (input_nav(ACTION_DOWN)) {
            ui->cursor = (ui->cursor + 1) % count;
            audio_play_sfx(SFX_MENU_MOVE);
        }
    }

    bool confirm = input_pressed(ACTION_CONFIRM) || input_pressed(ACTION_ATTACK);
    if (ui->tab == INV_TAB_ITEMS) {
        if (confirm) {
            world_use_item(w, ui->cursor);
        }
        if (input_pressed(ACTION_POTION)) {   /* Q organiza a mochila */
            inventory_sort(&w->inventory);
            audio_play_sfx(SFX_MENU_SELECT);
        }
    } else if (ui->tab == INV_TAB_EQUIPMENT && confirm) {
        if (w->equipment.slots[ui->cursor] == ITEM_NONE) {
            audio_play_sfx(SFX_ERROR);
        } else if (equipment_unequip(&w->equipment, &w->inventory, (EquipSlot)ui->cursor)) {
            world_refresh_stats(w);
            audio_play_sfx(SFX_MENU_BACK);
        } else {
            audio_play_sfx(SFX_ERROR);
            world_toast(w, COLOR_RED, "Sua mochila está cheia.");
        }
    }

    if (ui->cursor < ui->scroll) ui->scroll = ui->cursor;
    if (ui->cursor >= ui->scroll + ROWS) ui->scroll = ui->cursor - ROWS + 1;
    return false;
}

/* ------------------------------------------------------------------ */

static void render_item_details(const World *w, ItemId item, int x, int y, int width)
{
    if (item == ITEM_NONE) {
        text_draw(FONT_NORMAL, "Espaço vazio.", x, y, COLOR_GRAY, ALIGN_LEFT);
        return;
    }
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
        text_draw(FONT_SMALL, "Se equipar:", x, line, COLOR_GRAY, ALIGN_LEFT);
        text_draw(FONT_NORMAL, buf, x, line + 10,
                  (diff.atk + diff.def) >= 0 ? COLOR_GREEN : COLOR_RED, ALIGN_LEFT);
        line += 26;
    }
    const char *hint = def->type == ITEM_TYPE_CONSUMABLE ? "Enter: usar"
                     : item_is_equipment(item)          ? "Enter: equipar"
                                                        : "Venda na loja ou guarde.";
    text_draw(FONT_SMALL, hint, x, line, COLOR_GRAY, ALIGN_LEFT);
}

static void render_items(const InventoryUI *ui, const World *w, int x, int y)
{
    for (int row = 0; row < ROWS && ui->scroll + row < INVENTORY_SIZE; row++) {
        int idx = ui->scroll + row;
        const ItemStack *s = &w->inventory.slots[idx];
        int ry = y + row * ROW_H;
        if (idx == ui->cursor) render_panel_highlight(x, ry, 220, ROW_H - 1);
        if (s->item == ITEM_NONE) {
            text_draw(FONT_SMALL, "-", x + 10, ry + 4, COLOR_GRAY, ALIGN_LEFT);
            continue;
        }
        const ItemDef *def = item_def(s->item);
        render_item_icon(def->icon, x + 2, ry);
        text_draw(FONT_NORMAL, def->name, x + 22, ry + 4, COLOR_WHITE, ALIGN_LEFT);
        if (s->quantity > 1) {
            char q[16];
            SDL_snprintf(q, sizeof q, "x%d", s->quantity);
            text_draw(FONT_NORMAL, q, x + 214, ry + 4, COLOR_GRAY, ALIGN_RIGHT);
        }
    }
    char used[48];
    SDL_snprintf(used, sizeof used, "Espaços: %d/%d   (Q: organizar)", inventory_used_slots(&w->inventory),
                 INVENTORY_SIZE);
    text_draw(FONT_SMALL, used, x, y + ROWS * ROW_H + 4, COLOR_GRAY, ALIGN_LEFT);
    render_item_details(w, w->inventory.slots[ui->cursor].item, x + 236, y + 2, 140);
}

static void render_equipment(const InventoryUI *ui, const World *w, int x, int y)
{
    for (int i = 0; i < EQUIP_COUNT; i++) {
        int ry = y + i * 28;
        if (i == ui->cursor) render_panel_highlight(x, ry, 220, 26);
        text_draw(FONT_SMALL, equipment_slot_name((EquipSlot)i), x + 6, ry + 2, COLOR_GRAY, ALIGN_LEFT);
        ItemId item = w->equipment.slots[i];
        if (item == ITEM_NONE) {
            text_draw(FONT_NORMAL, "(vazio)", x + 26, ry + 13, COLOR_GRAY, ALIGN_LEFT);
        } else {
            render_item_icon(item_def(item)->icon, x + 6, ry + 9);
            text_draw(FONT_NORMAL, item_def(item)->name, x + 26, ry + 13, COLOR_WHITE, ALIGN_LEFT);
        }
    }
    StatBonus b = equipment_bonus(&w->equipment);
    char buf[96];
    SDL_snprintf(buf, sizeof buf, "Bônus: ATQ +%d  DEF +%d  VIDA +%d  MANA +%d", b.atk, b.def, b.max_hp, b.max_mp);
    text_draw(FONT_SMALL, buf, x, y + EQUIP_COUNT * 28 + 6, COLOR_GREEN, ALIGN_LEFT);
    text_draw(FONT_SMALL, "Enter: remover   (equipe pela aba Itens)", x, y + EQUIP_COUNT * 28 + 18,
              COLOR_GRAY, ALIGN_LEFT);
    render_item_details(w, w->equipment.slots[ui->cursor], x + 236, y + 2, 140);
}

static void stat_line(const char *label, const char *value, int x, int y)
{
    text_draw(FONT_NORMAL, label, x, y, COLOR_GRAY, ALIGN_LEFT);
    text_draw(FONT_NORMAL, value, x + 160, y, COLOR_WHITE, ALIGN_RIGHT);
}

static void render_status(const World *w, int x, int y)
{
    const Player *p = &w->player;
    char buf[64];
    int line = 14;

    SDL_snprintf(buf, sizeof buf, "%d", p->level);
    stat_line("Nível", buf, x, y);
    SDL_snprintf(buf, sizeof buf, "%d / %d", p->xp, player_xp_to_next(p));
    stat_line("Experiência", buf, x, y + line);
    SDL_snprintf(buf, sizeof buf, "%d / %d", p->hp, p->max_hp);
    stat_line("Vida", buf, x, y + line * 2);
    SDL_snprintf(buf, sizeof buf, "%d / %d", p->mp, p->max_mp);
    stat_line("Mana", buf, x, y + line * 3);
    SDL_snprintf(buf, sizeof buf, "%d (%d + %d)", p->atk, p->base_atk, p->atk - p->base_atk);
    stat_line("Ataque", buf, x, y + line * 4);
    SDL_snprintf(buf, sizeof buf, "%d (%d + %d)", p->def, p->base_def, p->def - p->base_def);
    stat_line("Defesa", buf, x, y + line * 5);
    SDL_snprintf(buf, sizeof buf, "%d", p->atk + p->level * 2 + 4);
    stat_line("Poder mágico", buf, x, y + line * 6);
    SDL_snprintf(buf, sizeof buf, "%d", p->gold);
    stat_line("Moedas", buf, x, y + line * 7);
    int t = (int)w->play_time;
    SDL_snprintf(buf, sizeof buf, "%02d:%02d:%02d", t / 3600, (t / 60) % 60, t % 60);
    stat_line("Tempo de jogo", buf, x, y + line * 8);

    /* retrato */
    int px = x + 230, py = y + 10;
    render_panel(px, py, 100, 110);
    render_sprite_ex(TEX_HERO, 0, 0, PLAYER_SPRITE_W, PLAYER_SPRITE_H, px + 26, py + 12, 48, 72, 0.0,
                     SDL_FLIP_NONE, COLOR_WHITE_MOD);
    text_draw(FONT_BOLD, "Herói", px + 50, py + 90, COLOR_GOLD, ALIGN_CENTER);
}

static void render_quests(const InventoryUI *ui, const World *w, int x, int y)
{
    int shown = 0, row = 0;
    QuestId selected = QUEST_NONE;
    for (int i = 0; i < QUEST_COUNT; i++) {
        QuestStatus st = w->quests.status[i];
        if (st == QUEST_NOT_STARTED) continue;
        if (row == ui->cursor) selected = (QuestId)i;
        int ry = y + row * ROW_H;
        if (row == ui->cursor) render_panel_highlight(x, ry, 220, ROW_H - 1);
        const QuestDef *q = quest_def((QuestId)i);
        text_draw(FONT_NORMAL, q->title, x + 6, ry + 4, st == QUEST_DONE ? COLOR_GRAY : COLOR_WHITE, ALIGN_LEFT);
        text_draw(FONT_SMALL, st == QUEST_DONE ? "Concluída" : "Ativa", x + 214, ry + 5,
                  st == QUEST_DONE ? COLOR_GREEN : COLOR_GOLD, ALIGN_RIGHT);
        row++;
        shown++;
    }
    if (shown == 0) {
        text_draw(FONT_NORMAL, "Nenhuma missão ainda. Procure quem tem um \"!\".", x + 6, y + 4, COLOR_GRAY,
                  ALIGN_LEFT);
        return;
    }
    if (selected != QUEST_NONE) {
        const QuestDef *q = quest_def(selected);
        int dx = x + 236;
        text_draw(FONT_BOLD, q->title, dx, y + 2, COLOR_GOLD, ALIGN_LEFT);
        char buf[128];
        SDL_snprintf(buf, sizeof buf, "Pedido por: %s", npc_def(q->giver)->name);
        text_draw(FONT_SMALL, buf, dx, y + 14, COLOR_GRAY, ALIGN_LEFT);
        int h = text_draw_wrapped(FONT_SMALL, q->objective, dx, y + 30, 140, COLOR_WHITE, -1);
        if (w->quests.status[selected] == QUEST_ACTIVE) {
            SDL_snprintf(buf, sizeof buf, "Progresso: %d/%d",
                         quest_progress(&w->quests, selected, &w->inventory), q->amount);
            text_draw(FONT_NORMAL, buf, dx, y + 36 + h, COLOR_WHITE, ALIGN_LEFT);
        }
        SDL_snprintf(buf, sizeof buf, "Recompensa: %d moedas, %d XP", q->reward_gold, q->reward_xp);
        text_draw_wrapped(FONT_SMALL, buf, dx, y + 52 + h, 140, COLOR_GOLD, -1);
        if (q->reward_item != ITEM_NONE) {
            render_item_icon(item_def(q->reward_item)->icon, dx, y + 76 + h);
            text_draw(FONT_SMALL, item_def(q->reward_item)->name, dx + 20, y + 80 + h, COLOR_WHITE, ALIGN_LEFT);
        }
    }
}

void inventory_ui_render(const InventoryUI *ui, const World *w)
{
    render_fill(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, (SDL_Color){ 0, 0, 0, 130 });
    render_panel(PANEL_X, PANEL_Y, PANEL_W, PANEL_H);

    int tab_w = (PANEL_W - 20) / INV_TAB_COUNT;
    for (int i = 0; i < INV_TAB_COUNT; i++) {
        int tx = PANEL_X + 10 + i * tab_w;
        if ((int)ui->tab == i) render_panel_highlight(tx + 2, PANEL_Y + 7, tab_w - 4, 15);
        text_draw(FONT_BOLD, s_tab_names[i], tx + tab_w / 2, PANEL_Y + 10,
                  (int)ui->tab == i ? COLOR_GOLD : COLOR_GRAY, ALIGN_CENTER);
    }
    render_fill(PANEL_X + 8, PANEL_Y + 26, PANEL_W - 16, 1, (SDL_Color){ 196, 160, 92, 255 });

    int cx = PANEL_X + 12, cy = PANEL_Y + 34;
    switch (ui->tab) {
    case INV_TAB_ITEMS:     render_items(ui, w, cx, cy); break;
    case INV_TAB_EQUIPMENT: render_equipment(ui, w, cx, cy); break;
    case INV_TAB_STATUS:    render_status(w, cx + 10, cy + 6); break;
    case INV_TAB_QUESTS:    render_quests(ui, w, cx, cy); break;
    default: break;
    }

    if (w->toasts[0].time > 0.0f) {
        text_draw(FONT_SMALL, w->toasts[0].text, PANEL_X + PANEL_W / 2, PANEL_Y + PANEL_H - 26,
                  w->toasts[0].color, ALIGN_CENTER);
    }
    text_draw(FONT_SMALL, "Setas esq/dir: abas   Cima/baixo: escolher   Enter: confirmar   Esc/I: fechar",
              PANEL_X + PANEL_W / 2, PANEL_Y + PANEL_H - 13, COLOR_GRAY, ALIGN_CENTER);
}

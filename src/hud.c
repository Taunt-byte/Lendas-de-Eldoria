#include "hud.h"

#include <stdio.h>

#include "input.h"
#include "render.h"
#include "text.h"

static void render_status(const World *w)
{
    const Player *p = &w->player;
    char buf[48];

    render_panel(4, 4, 132, 46);

    SDL_snprintf(buf, sizeof buf, "Nv %d", p->level);
    text_draw(FONT_BOLD, buf, 10, 8, COLOR_GOLD, ALIGN_LEFT);

    SDL_snprintf(buf, sizeof buf, "%d", p->gold);
    render_ui_icon(ICON_COIN, 122 - text_width(FONT_SMALL, buf) - 10, 10);
    text_draw(FONT_SMALL, buf, 128, 9, COLOR_GOLD, ALIGN_RIGHT);

    render_ui_icon(ICON_HEART, 9, 20);
    bool low = p->hp <= p->max_hp / 4;
    SDL_Color hp_color = low && ((SDL_GetTicks() / 250) % 2) ? COLOR_ORANGE : COLOR_RED;
    render_bar(20, 20, 70, 8, p->hp, p->max_hp, hp_color);
    SDL_snprintf(buf, sizeof buf, "%d/%d", p->hp, p->max_hp);
    text_draw(FONT_SMALL, buf, 128, 19, COLOR_WHITE, ALIGN_RIGHT);

    render_ui_icon(ICON_MANA, 9, 31);
    render_bar(20, 31, 70, 7, p->mp, p->max_mp, COLOR_BLUE);
    SDL_snprintf(buf, sizeof buf, "%d/%d", p->mp, p->max_mp);
    text_draw(FONT_SMALL, buf, 128, 30, COLOR_WHITE, ALIGN_RIGHT);

    render_bar(9, 42, 119, 4, p->xp, player_xp_to_next(p), COLOR_GREEN);
}

static void render_quest_tracker(const World *w)
{
    int y = 6;
    int shown = 0;
    for (int i = 0; i < QUEST_COUNT && shown < 2; i++) {
        if (w->quests.status[i] != QUEST_ACTIVE) continue;
        const QuestDef *q = quest_def((QuestId)i);
        bool done = quest_goal_reached(&w->quests, (QuestId)i, &w->inventory);
        char line[96];
        if (done) {
            SDL_snprintf(line, sizeof line, "Volte para: %s", npc_def(q->giver)->name);
        } else {
            SDL_snprintf(line, sizeof line, "%s (%d/%d)", q->objective,
                         quest_progress(&w->quests, (QuestId)i, &w->inventory), q->amount);
        }
        text_draw_shadow(FONT_BOLD, q->title, VIRTUAL_WIDTH - 8, y, COLOR_GOLD, ALIGN_RIGHT);
        text_draw_shadow(FONT_SMALL, line, VIRTUAL_WIDTH - 8, y + 10, done ? COLOR_GREEN : COLOR_WHITE,
                         ALIGN_RIGHT);
        y += 24;
        shown++;
    }
}

static void render_toasts(const World *w)
{
    int y = 56;
    for (int i = 0; i < MAX_TOASTS; i++) {
        const Toast *t = &w->toasts[i];
        if (t->time <= 0.0f) continue;
        SDL_Color c = t->color;
        c.a = (Uint8)clampi((int)(t->time / 0.5f * 255.0f), 0, 255);
        text_draw_shadow(FONT_SMALL, t->text, 8, y, c, ALIGN_LEFT);
        y += 11;
    }
}

static void render_banner(const World *w)
{
    if (w->banner_timer <= 0.0f) return;
    float t = w->banner_timer;
    int alpha = clampi((int)((t > 2.5f ? (3.0f - t) * 2.0f : t / 0.8f) * 255.0f), 0, 255);
    SDL_Color c = COLOR_WHITE;
    c.a = (Uint8)alpha;
    int width = text_width(FONT_BOLD, w->map.name) + 40;
    int x = (VIRTUAL_WIDTH - width) / 2;
    render_fill(x, 60, width, 20, (SDL_Color){ 10, 8, 20, (Uint8)(alpha * 3 / 5) });
    render_fill(x + 10, 78, width - 20, 1, (SDL_Color){ 196, 160, 92, (Uint8)alpha });
    text_draw_shadow(FONT_BOLD, w->map.name, VIRTUAL_WIDTH / 2, 65, c, ALIGN_CENTER);
}

static void render_controls_hint(const World *w)
{
    if (w->play_time > 90.0) return;
    char buf[160];
    SDL_snprintf(buf, sizeof buf, "%s atacar · %s magia · %s poção · %s falar · %s inventário · Esc menu",
                 input_key_name(ACTION_ATTACK), input_key_name(ACTION_SKILL),
                 input_key_name(ACTION_POTION), input_key_name(ACTION_INTERACT),
                 input_key_name(ACTION_INVENTORY));
    text_draw_shadow(FONT_SMALL, buf, VIRTUAL_WIDTH / 2, VIRTUAL_HEIGHT - 12, COLOR_GRAY, ALIGN_CENTER);
}

void hud_render(const World *w)
{
    render_status(w);
    render_quest_tracker(w);
    render_toasts(w);
    render_banner(w);

    bool boss_fight = w->boss != NULL && w->boss->active && w->boss_awake && w->boss->state != ENEMY_DEAD;
    if (boss_fight) {
        enemy_render_boss_bar(w->boss);
    }
    if (!w->dialog.active && !boss_fight) {
        render_controls_hint(w);
    }
}

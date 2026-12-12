#include "menu.h"

#include <math.h>
#include <stdio.h>

#include "audio.h"
#include "input.h"
#include "render.h"
#include "save.h"
#include "text.h"

#define ITEM_H 18

void menu_reset(MenuState *m)
{
    m->cursor = 0;
    m->time = 0.0f;
}

static bool is_enabled(const bool *enabled, int i)
{
    return enabled == NULL || enabled[i];
}

int menu_list_update(MenuState *m, int count, const bool *enabled, float dt)
{
    m->time += dt;
    if (count <= 0) return MENU_NONE;

    /* garante que o cursor comece numa opcao valida */
    for (int guard = 0; guard < count && !is_enabled(enabled, m->cursor); guard++) {
        m->cursor = (m->cursor + 1) % count;
    }

    int step = 0;
    if (input_nav(ACTION_UP)) step = -1;
    if (input_nav(ACTION_DOWN)) step = 1;
    if (step != 0) {
        int c = m->cursor;
        for (int guard = 0; guard < count; guard++) {
            c = (c + step + count) % count;
            if (is_enabled(enabled, c)) break;
        }
        m->cursor = c;
        audio_play_sfx(SFX_MENU_MOVE);
    }
    if (input_pressed(ACTION_CONFIRM) || input_pressed(ACTION_ATTACK)) {
        if (is_enabled(enabled, m->cursor)) {
            audio_play_sfx(SFX_MENU_SELECT);
            return m->cursor;
        }
        audio_play_sfx(SFX_ERROR);
    }
    if (input_pressed(ACTION_CANCEL)) {
        audio_play_sfx(SFX_MENU_BACK);
        return MENU_CANCEL;
    }
    return MENU_NONE;
}

void menu_list_render(const MenuState *m, const char *const *labels, const bool *enabled,
                      int count, int center_x, int y, int width)
{
    for (int i = 0; i < count; i++) {
        int ry = y + i * ITEM_H;
        bool on = is_enabled(enabled, i);
        if (i == m->cursor) {
            render_panel_highlight(center_x - width / 2, ry - 2, width, ITEM_H - 2);
            int bob = (int)(sinf(m->time * 6.0f) * 1.5f);
            render_ui_icon(ICON_CURSOR, center_x - width / 2 + 6 + bob, ry + 2);
        }
        SDL_Color c = !on ? (SDL_Color){ 90, 86, 100, 255 } : (i == m->cursor ? COLOR_GOLD : COLOR_WHITE);
        text_draw(FONT_NORMAL, labels[i], center_x, ry + 1, c, ALIGN_CENTER);
    }
}

/* ------------------------------------------------------------------ */
/* Titulo                                                              */
/* ------------------------------------------------------------------ */

void menu_title_enabled(bool enabled[TITLE_COUNT])
{
    for (int i = 0; i < TITLE_COUNT; i++) enabled[i] = true;
    enabled[TITLE_LOAD] = save_latest_slot() >= 0;
}

void menu_render_title(const MenuState *m)
{
    render_sprite(TEX_TITLE, 0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, 0, 0, SDL_FLIP_NONE);

    int y = 40 + (int)(sinf(m->time * 1.5f) * 2.0f);
    text_draw(FONT_TITLE, "Lendas de Eldoria", VIRTUAL_WIDTH / 2 + 2, y + 2, (SDL_Color){ 30, 10, 30, 200 },
              ALIGN_CENTER);
    text_draw(FONT_TITLE, "Lendas de Eldoria", VIRTUAL_WIDTH / 2, y, COLOR_GOLD, ALIGN_CENTER);
    text_draw_shadow(FONT_NORMAL, "Uma aventura em pixel art", VIRTUAL_WIDTH / 2, y + 32, COLOR_WHITE,
                     ALIGN_CENTER);

    static const char *const labels[TITLE_COUNT] = { "Novo Jogo", "Carregar Jogo", "Opções", "Sair" };
    bool enabled[TITLE_COUNT];
    menu_title_enabled(enabled);
    render_panel(VIRTUAL_WIDTH / 2 - 80, 118, 160, TITLE_COUNT * ITEM_H + 14);
    menu_list_render(m, labels, enabled, TITLE_COUNT, VIRTUAL_WIDTH / 2, 126, 140);

    text_draw_shadow(FONT_SMALL, "v" GAME_VERSION "  ·  Feito em C com SDL2", VIRTUAL_WIDTH / 2,
                     VIRTUAL_HEIGHT - 14, COLOR_GRAY, ALIGN_CENTER);
}

/* ------------------------------------------------------------------ */
/* Pausa                                                               */
/* ------------------------------------------------------------------ */

void menu_render_pause(const MenuState *m)
{
    static const char *const labels[PAUSE_COUNT] = {
        "Continuar", "Inventário", "Salvar Jogo", "Carregar Jogo", "Opções", "Menu Principal"
    };
    render_fill(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, (SDL_Color){ 0, 0, 0, 140 });
    int h = PAUSE_COUNT * ITEM_H + 34;
    int y = (VIRTUAL_HEIGHT - h) / 2;
    render_panel(VIRTUAL_WIDTH / 2 - 85, y, 170, h);
    text_draw(FONT_BOLD, "Pausado", VIRTUAL_WIDTH / 2, y + 8, COLOR_GOLD, ALIGN_CENTER);
    menu_list_render(m, labels, NULL, PAUSE_COUNT, VIRTUAL_WIDTH / 2, y + 26, 150);
}

/* ------------------------------------------------------------------ */
/* Slots                                                               */
/* ------------------------------------------------------------------ */

int menu_slots_update(MenuState *m, bool saving, float dt)
{
    bool enabled[SAVE_SLOTS];
    for (int i = 0; i < SAVE_SLOTS; i++) {
        SaveInfo info;
        enabled[i] = saving || save_peek(i, &info);
    }
    return menu_list_update(m, SAVE_SLOTS, enabled, dt);
}

void menu_render_slots(const MenuState *m, bool saving)
{
    render_fill(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, (SDL_Color){ 0, 0, 0, 150 });
    int w = 300, h = 150;
    int x = (VIRTUAL_WIDTH - w) / 2, y = (VIRTUAL_HEIGHT - h) / 2;
    render_panel(x, y, w, h);
    text_draw(FONT_BOLD, saving ? "Salvar Jogo" : "Carregar Jogo", VIRTUAL_WIDTH / 2, y + 8, COLOR_GOLD,
              ALIGN_CENTER);

    for (int i = 0; i < SAVE_SLOTS; i++) {
        SaveInfo info;
        bool exists = save_peek(i, &info);
        int ry = y + 28 + i * 36;
        if (i == m->cursor) render_panel_highlight(x + 10, ry, w - 20, 32);
        char title[32];
        SDL_snprintf(title, sizeof title, "Espaço %d", i + 1);
        text_draw(FONT_BOLD, title, x + 20, ry + 4, i == m->cursor ? COLOR_GOLD : COLOR_WHITE, ALIGN_LEFT);
        if (exists) {
            int t = (int)info.play_time;
            char line[128];
            SDL_snprintf(line, sizeof line, "Nv %d  ·  %s  ·  %02d:%02d:%02d  ·  %d moedas", info.level,
                         info.map_name, t / 3600, (t / 60) % 60, t % 60, info.gold);
            text_draw(FONT_SMALL, line, x + 20, ry + 17, COLOR_WHITE, ALIGN_LEFT);
        } else {
            text_draw(FONT_SMALL, "Vazio", x + 20, ry + 17, COLOR_GRAY, ALIGN_LEFT);
        }
    }
    text_draw(FONT_SMALL, "Enter: confirmar   Esc: voltar", VIRTUAL_WIDTH / 2, y + h - 14, COLOR_GRAY,
              ALIGN_CENTER);
}

/* ------------------------------------------------------------------ */
/* Opcoes                                                              */
/* ------------------------------------------------------------------ */

enum { OPT_MUSIC = 0, OPT_SFX, OPT_FULLSCREEN, OPT_VSYNC, OPT_DEBUG, OPT_BACK, OPT_COUNT };

bool menu_options_update(MenuState *m, Settings *s, bool *fullscreen_changed, float dt)
{
    *fullscreen_changed = false;
    int choice = menu_list_update(m, OPT_COUNT, NULL, dt);
    int delta = 0;
    if (input_nav(ACTION_LEFT)) delta = -1;
    if (input_nav(ACTION_RIGHT)) delta = 1;

    bool toggle = choice == m->cursor && choice >= 0;
    switch (m->cursor) {
    case OPT_MUSIC:
        if (delta != 0) {
            s->music_volume = clampi(s->music_volume + delta * 16, 0, 128);
            audio_set_volumes(s->music_volume, s->sfx_volume);
            audio_play_sfx(SFX_MENU_MOVE);
        }
        break;
    case OPT_SFX:
        if (delta != 0) {
            s->sfx_volume = clampi(s->sfx_volume + delta * 16, 0, 128);
            audio_set_volumes(s->music_volume, s->sfx_volume);
            audio_play_sfx(SFX_COIN);
        }
        break;
    case OPT_FULLSCREEN:
        if (toggle || delta != 0) {
            s->fullscreen = !s->fullscreen;
            *fullscreen_changed = true;
        }
        break;
    case OPT_VSYNC:
        if (toggle || delta != 0) s->vsync = !s->vsync;
        break;
    case OPT_DEBUG:
        if (toggle || delta != 0) s->show_debug = !s->show_debug;
        break;
    default:
        break;
    }

    if (choice == MENU_CANCEL || choice == OPT_BACK) {
        settings_save_user(s);
        return true;
    }
    return false;
}

void menu_render_options(const MenuState *m, const Settings *s)
{
    render_fill(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, (SDL_Color){ 0, 0, 0, 150 });
    int w = 260, h = OPT_COUNT * ITEM_H + 52;
    int x = (VIRTUAL_WIDTH - w) / 2, y = (VIRTUAL_HEIGHT - h) / 2;
    render_panel(x, y, w, h);
    text_draw(FONT_BOLD, "Opções", VIRTUAL_WIDTH / 2, y + 8, COLOR_GOLD, ALIGN_CENTER);

    char labels[OPT_COUNT][64];
    SDL_snprintf(labels[OPT_MUSIC], 64, "Música:  < %d%% >", s->music_volume * 100 / 128);
    SDL_snprintf(labels[OPT_SFX], 64, "Efeitos:  < %d%% >", s->sfx_volume * 100 / 128);
    SDL_snprintf(labels[OPT_FULLSCREEN], 64, "Tela cheia:  %s", s->fullscreen ? "Sim" : "Não");
    SDL_snprintf(labels[OPT_VSYNC], 64, "VSync:  %s", s->vsync ? "Sim" : "Não");
    SDL_snprintf(labels[OPT_DEBUG], 64, "Mostrar FPS:  %s", s->show_debug ? "Sim" : "Não");
    SDL_snprintf(labels[OPT_BACK], 64, "Voltar");
    const char *ptrs[OPT_COUNT];
    for (int i = 0; i < OPT_COUNT; i++) ptrs[i] = labels[i];
    menu_list_render(m, ptrs, NULL, OPT_COUNT, VIRTUAL_WIDTH / 2, y + 28, w - 30);
    text_draw(FONT_SMALL, "Esq/Dir: ajustar   (VSync vale ao reiniciar)", VIRTUAL_WIDTH / 2, y + h - 16,
              COLOR_GRAY, ALIGN_CENTER);
}

/* ------------------------------------------------------------------ */
/* Game over e vitoria                                                 */
/* ------------------------------------------------------------------ */

void menu_render_game_over(const MenuState *m)
{
    int fade = clampi((int)(m->time * 200.0f), 0, 190);
    render_fill(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, (SDL_Color){ 30, 0, 8, (Uint8)fade });
    text_draw(FONT_TITLE, "Você caiu...", VIRTUAL_WIDTH / 2, 60, COLOR_RED, ALIGN_CENTER);
    text_draw_shadow(FONT_NORMAL, "Mas as lendas nunca terminam assim.", VIRTUAL_WIDTH / 2, 96, COLOR_WHITE,
                     ALIGN_CENTER);
    if (m->time < 0.8f) return;

    static const char *const labels[GAMEOVER_COUNT] = {
        "Renascer na vila (perde 25% das moedas)", "Carregar jogo salvo", "Menu Principal"
    };
    bool enabled[GAMEOVER_COUNT] = { true, save_latest_slot() >= 0, true };
    render_panel(VIRTUAL_WIDTH / 2 - 130, 130, 260, GAMEOVER_COUNT * ITEM_H + 14);
    menu_list_render(m, labels, enabled, GAMEOVER_COUNT, VIRTUAL_WIDTH / 2, 138, 240);
}

void menu_render_victory(const MenuState *m, const World *w)
{
    render_sprite(TEX_TITLE, 0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, 0, 0, SDL_FLIP_NONE);
    render_fill(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, (SDL_Color){ 10, 6, 20, 150 });

    static const char *const credits[] = {
        "LENDAS DE ELDORIA",
        "",
        "O Rei Sombrio foi derrotado",
        "e a luz voltou a brilhar sobre Eldoria.",
        "",
        "Na Vila de Aurora, o Ancião Bartolomeu",
        "contou sua história ao redor da fogueira,",
        "e ela se tornou a maior de todas as lendas.",
        "",
        "— Obrigado por jogar! —",
    };
    int n = ARRAY_LEN(credits);
    float scroll = SDL_min(m->time * 18.0f, 150.0f);
    int y = VIRTUAL_HEIGHT - (int)scroll;
    for (int i = 0; i < n; i++) {
        FontId f = i == 0 ? FONT_BOLD : FONT_NORMAL;
        text_draw_shadow(f, credits[i], VIRTUAL_WIDTH / 2, y + i * 14, i == 0 ? COLOR_GOLD : COLOR_WHITE,
                         ALIGN_CENTER);
    }

    int t = (int)w->play_time;
    char stats[128];
    SDL_snprintf(stats, sizeof stats, "Nível %d  ·  Tempo %02d:%02d:%02d  ·  %d moedas", w->player.level,
                 t / 3600, (t / 60) % 60, t % 60, w->player.gold);
    text_draw_shadow(FONT_SMALL, stats, VIRTUAL_WIDTH / 2, 12, COLOR_GOLD, ALIGN_CENTER);

    if (m->time > 6.0f && ((int)(m->time * 2.0f) % 2) == 0) {
        text_draw_shadow(FONT_SMALL, "Pressione Enter para voltar ao título", VIRTUAL_WIDTH / 2,
                         VIRTUAL_HEIGHT - 14, COLOR_GRAY, ALIGN_CENTER);
    }
}

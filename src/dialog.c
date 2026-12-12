#include "dialog.h"

#include <stdarg.h>
#include <stdio.h>

#include "audio.h"
#include "input.h"
#include "render.h"
#include "text.h"

#define CHARS_PER_SECOND 48.0f

#define BOX_X  12
#define BOX_W  (VIRTUAL_WIDTH - 24)
#define BOX_H  72
#define BOX_Y  (VIRTUAL_HEIGHT - BOX_H - 8)

void dialog_begin(Dialog *d, const char *speaker)
{
    SDL_memset(d, 0, sizeof *d);
    SDL_strlcpy(d->speaker, speaker, sizeof d->speaker);
    d->active = true;
}

void dialog_add_line(Dialog *d, const char *fmt, ...)
{
    if (d->line_count >= DIALOG_MAX_LINES) return;
    va_list args;
    va_start(args, fmt);
    vsnprintf(d->lines[d->line_count], DIALOG_LINE_LEN, fmt, args);
    va_end(args);
    d->line_count++;
}

void dialog_set_choice(Dialog *d, const char *yes, const char *no)
{
    d->has_choice = true;
    SDL_strlcpy(d->choices[0], yes, sizeof d->choices[0]);
    SDL_strlcpy(d->choices[1], no, sizeof d->choices[1]);
    d->choice = 0;
}

void dialog_set_action(Dialog *d, DialogAction action, int param)
{
    d->action = action;
    d->action_param = param;
}

static void close_dialog(Dialog *d)
{
    d->active = false;
    d->just_closed = true;
}

void dialog_update(Dialog *d, float dt)
{
    if (!d->active || d->line_count == 0) {
        if (d->active) close_dialog(d);
        return;
    }

    int total = text_char_count(d->lines[d->current]);

    if (d->choosing) {
        if (input_nav(ACTION_LEFT) || input_nav(ACTION_UP) ||
            input_nav(ACTION_RIGHT) || input_nav(ACTION_DOWN)) {
            d->choice = 1 - d->choice;
            audio_play_sfx(SFX_MENU_MOVE);
        }
        if (input_pressed(ACTION_CONFIRM) || input_pressed(ACTION_ATTACK)) {
            audio_play_sfx(SFX_MENU_SELECT);
            close_dialog(d);
        } else if (input_pressed(ACTION_CANCEL)) {
            d->choice = 1;
            audio_play_sfx(SFX_MENU_BACK);
            close_dialog(d);
        }
        return;
    }

    /* maquina de escrever */
    if (d->chars_shown < (float)total) {
        d->chars_shown += CHARS_PER_SECOND * dt;
        d->blip_timer -= dt;
        if (d->blip_timer <= 0.0f) {
            audio_play_sfx(SFX_TALK);
            d->blip_timer = 0.07f;
        }
    }

    bool advance = input_pressed(ACTION_CONFIRM) || input_pressed(ACTION_ATTACK);
    if (!advance) {
        return;
    }

    if (d->chars_shown < (float)total) {
        d->chars_shown = (float)total;   /* mostra o resto de uma vez */
        return;
    }

    if (d->current + 1 < d->line_count) {
        d->current++;
        d->chars_shown = 0.0f;
    } else if (d->has_choice) {
        d->choosing = true;
    } else {
        close_dialog(d);
    }
}

void dialog_render(const Dialog *d)
{
    if (!d->active || d->line_count == 0) {
        return;
    }

    render_panel(BOX_X, BOX_Y, BOX_W, BOX_H);

    /* plaquinha com o nome */
    int name_w = text_width(FONT_BOLD, d->speaker) + 14;
    render_panel(BOX_X + 8, BOX_Y - 12, name_w, 15);
    text_draw(FONT_BOLD, d->speaker, BOX_X + 15, BOX_Y - 9, COLOR_GOLD, ALIGN_LEFT);

    text_draw_wrapped(FONT_NORMAL, d->lines[d->current], BOX_X + 10, BOX_Y + 9,
                      BOX_W - 20, COLOR_WHITE, d->choosing ? -1 : (int)d->chars_shown);

    if (d->choosing) {
        for (int i = 0; i < 2; i++) {
            int cx = BOX_X + BOX_W - 150 + i * 72;
            int cy = BOX_Y + BOX_H - 20;
            if (i == d->choice) {
                render_panel_highlight(cx - 4, cy - 2, 66, 14);
            }
            text_draw(FONT_NORMAL, d->choices[i], cx + 29, cy, i == d->choice ? COLOR_GOLD : COLOR_GRAY,
                      ALIGN_CENTER);
        }
    } else {
        int total = text_char_count(d->lines[d->current]);
        if (d->chars_shown >= (float)total && ((SDL_GetTicks() / 400) % 2) == 0) {
            /* indicador de "continuar" */
            render_fill(BOX_X + BOX_W - 16, BOX_Y + BOX_H - 12, 6, 2, COLOR_GOLD);
            render_fill(BOX_X + BOX_W - 15, BOX_Y + BOX_H - 10, 4, 2, COLOR_GOLD);
            render_fill(BOX_X + BOX_W - 14, BOX_Y + BOX_H - 8, 2, 2, COLOR_GOLD);
        }
    }
}

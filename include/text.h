#ifndef ELDORIA_TEXT_H
#define ELDORIA_TEXT_H

#include "common.h"

/*
 * Modulo Text
 * Desenha texto com SDL_ttf. As coordenadas sao da resolucao interna
 * (480x270), mas a fonte e rasterizada no tamanho REAL da tela
 * (tamanho_base x escala), entao o texto fica nitido em qualquer janela.
 * Texturas de textos repetidos ficam em cache (LRU).
 */

typedef enum FontId {
    FONT_SMALL = 0,  /* HUD, descricoes */
    FONT_NORMAL,     /* dialogos, menus */
    FONT_BOLD,       /* titulos de painel */
    FONT_TITLE,      /* logotipo */
    FONT_COUNT
} FontId;

typedef enum TextAlign {
    ALIGN_LEFT = 0,
    ALIGN_CENTER,
    ALIGN_RIGHT
} TextAlign;

bool text_init(void);
void text_shutdown(void);

/* Chamar no inicio de cada frame: recarrega as fontes se a escala mudou. */
void text_begin_frame(void);

void text_draw(FontId font, const char *str, int x, int y, SDL_Color color, TextAlign align);

/* Texto com sombra de 1px (legivel sobre o mapa) */
void text_draw_shadow(FontId font, const char *str, int x, int y, SDL_Color color, TextAlign align);

/* Largura/altura em pixels da resolucao interna */
int text_width(FontId font, const char *str);
int text_line_height(FontId font);

/*
 * Texto com quebra de linha automatica (respeita '\n').
 * max_chars < 0 desenha tudo; >= 0 limita (efeito maquina de escrever).
 * Retorna a altura total ocupada.
 */
int text_draw_wrapped(FontId font, const char *str, int x, int y, int max_width,
                      SDL_Color color, int max_chars);

/* Numero de caracteres (codepoints UTF-8) de uma string */
int text_char_count(const char *str);

#endif /* ELDORIA_TEXT_H */

#ifndef ELDORIA_RENDER_H
#define ELDORIA_RENDER_H

#include "common.h"

/*
 * Modulo Render
 * Dono do SDL_Renderer e de todas as texturas (sprite sheets).
 * Oferece primitivas de desenho em coordenadas da resolucao interna
 * (480x270), usadas por mapa, entidades e interface.
 */

typedef enum TextureId {
    TEX_TILESET = 0,
    TEX_HERO,
    TEX_NPCS,
    TEX_ENEMIES,
    TEX_BOSS,
    TEX_ITEMS,
    TEX_EFFECTS,
    TEX_ICONS,
    TEX_TITLE,
    TEX_COUNT
} TextureId;

/* Icones 8x8 de interface (assets/ui/icons.png) */
typedef enum UiIcon {
    ICON_HEART = 0,
    ICON_MANA,
    ICON_COIN,
    ICON_CURSOR,
    ICON_XP,
    ICON_SWORD,
    ICON_SHIELD,
    ICON_KEY
} UiIcon;

/* Paleta da interface */
#define COLOR_WHITE      ((SDL_Color){ 245, 240, 230, 255 })
#define COLOR_GRAY       ((SDL_Color){ 150, 146, 160, 255 })
#define COLOR_DARK       ((SDL_Color){  20,  16,  28, 255 })
#define COLOR_GOLD       ((SDL_Color){ 244, 204,  90, 255 })
#define COLOR_RED        ((SDL_Color){ 226,  72,  72, 255 })
#define COLOR_GREEN      ((SDL_Color){ 110, 210, 110, 255 })
#define COLOR_BLUE       ((SDL_Color){  96, 150, 250, 255 })
#define COLOR_PURPLE     ((SDL_Color){ 190, 130, 250, 255 })
#define COLOR_ORANGE     ((SDL_Color){ 250, 160,  70, 255 })
#define COLOR_WHITE_MOD  ((SDL_Color){ 255, 255, 255, 255 })  /* sem tingimento */

bool render_init(SDL_Renderer *renderer);
void render_shutdown(void);

SDL_Renderer *render_renderer(void);
SDL_Texture  *render_texture(TextureId id);

void render_fill(int x, int y, int w, int h, SDL_Color color);
void render_outline(int x, int y, int w, int h, SDL_Color color);

/* Copia um recorte (sx,sy,sw,sh) da textura para (dx,dy) no mesmo tamanho */
void render_sprite(TextureId id, int sx, int sy, int sw, int sh,
                   int dx, int dy, SDL_RendererFlip flip);

/* Versao completa: tamanho de destino, rotacao e cor/alpha (mod.a = alpha) */
void render_sprite_ex(TextureId id, int sx, int sy, int sw, int sh,
                      int dx, int dy, int dw, int dh,
                      double angle, SDL_RendererFlip flip, SDL_Color mod);

void render_tile(int tile, int dx, int dy);
void render_item_icon(int icon, int dx, int dy);
void render_ui_icon(UiIcon icon, int dx, int dy);

/* Caixa de interface no estilo do jogo */
void render_panel(int x, int y, int w, int h);
void render_panel_highlight(int x, int y, int w, int h);

/* Barra de valor (vida, mana, xp) */
void render_bar(int x, int y, int w, int h, int value, int max, SDL_Color fill);

#endif /* ELDORIA_RENDER_H */

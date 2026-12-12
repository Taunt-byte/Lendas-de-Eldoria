#ifndef ELDORIA_GAME_H
#define ELDORIA_GAME_H

#include "common.h"
#include "inventory_ui.h"
#include "menu.h"
#include "settings.h"
#include "shop.h"
#include "world.h"

/*
 * Modulo Game
 * Dono da janela e do loop principal (passo fixo de 60 Hz com
 * renderizacao interpolada). Gerencia as CENAS (titulo, jogando,
 * game over, vitoria) e as SOBREPOSICOES (pausa, inventario, loja,
 * slots, opcoes), decidindo quem recebe a entrada a cada tick.
 */

typedef enum Scene {
    SCENE_TITLE = 0,
    SCENE_PLAYING,
    SCENE_GAME_OVER,
    SCENE_VICTORY
} Scene;

typedef enum Overlay {
    OVERLAY_NONE = 0,
    OVERLAY_PAUSE,
    OVERLAY_INVENTORY,
    OVERLAY_SHOP,
    OVERLAY_SLOTS,
    OVERLAY_OPTIONS
} Overlay;

typedef struct Game {
    SDL_Window   *window;
    SDL_Renderer *renderer;
    Settings      settings;
    bool          running;

    Scene   scene;
    Overlay overlay;
    Overlay return_overlay;   /* para onde voltar ao fechar slots/opcoes */
    bool    slots_saving;

    World       world;
    MenuState   menu;          /* menu da cena atual */
    MenuState   sub_menu;      /* slots / opcoes */
    InventoryUI inv_ui;
    ShopUI      shop;

    /* desempenho */
    int    fps;
    int    frame_counter;
    double fps_timer;
} Game;

bool game_init(Game *game);
void game_run(Game *game);
void game_shutdown(Game *game);

/* Um tick de logica (usado tambem pelo teste automatizado). */
void game_tick(Game *game, float dt);
void game_render(Game *game, float alpha);

#endif /* ELDORIA_GAME_H */

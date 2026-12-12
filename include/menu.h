#ifndef ELDORIA_MENU_H
#define ELDORIA_MENU_H

#include "settings.h"
#include "world.h"

/*
 * Modulo Menu
 * Telas fora do jogo: titulo, pausa, escolha de slot, opcoes,
 * game over e creditos de vitoria. Cada tela tem uma funcao de update
 * (que devolve a opcao escolhida) e uma de render; o Game decide o que
 * fazer com a escolha.
 */

#define MENU_NONE    (-1)
#define MENU_CANCEL  (-2)

typedef struct MenuState {
    int   cursor;
    float time;
} MenuState;

void menu_reset(MenuState *m);

/* Lista vertical generica. enabled pode ser NULL (tudo habilitado). */
int menu_list_update(MenuState *m, int count, const bool *enabled, float dt);
void menu_list_render(const MenuState *m, const char *const *labels, const bool *enabled,
                      int count, int center_x, int y, int width);

/* ---- Titulo ---- */
typedef enum TitleOption { TITLE_NEW = 0, TITLE_LOAD, TITLE_OPTIONS, TITLE_QUIT, TITLE_COUNT } TitleOption;
void menu_title_enabled(bool enabled[TITLE_COUNT]);
void menu_render_title(const MenuState *m);

/* ---- Pausa ---- */
typedef enum PauseOption {
    PAUSE_RESUME = 0, PAUSE_INVENTORY, PAUSE_SAVE, PAUSE_LOAD, PAUSE_OPTIONS, PAUSE_TITLE, PAUSE_COUNT
} PauseOption;
void menu_render_pause(const MenuState *m);

/* ---- Slots (salvar/carregar) ---- */
int  menu_slots_update(MenuState *m, bool saving, float dt);
void menu_render_slots(const MenuState *m, bool saving);

/* ---- Opcoes ---- retorna true ao sair; *fullscreen_changed avisa o Game */
bool menu_options_update(MenuState *m, Settings *s, bool *fullscreen_changed, float dt);
void menu_render_options(const MenuState *m, const Settings *s);

/* ---- Game over ---- */
typedef enum GameOverOption { GAMEOVER_RESPAWN = 0, GAMEOVER_LOAD, GAMEOVER_TITLE, GAMEOVER_COUNT } GameOverOption;
void menu_render_game_over(const MenuState *m);

/* ---- Vitoria ---- */
void menu_render_victory(const MenuState *m, const World *w);

#endif /* ELDORIA_MENU_H */

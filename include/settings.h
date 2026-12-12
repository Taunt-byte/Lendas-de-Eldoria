#ifndef ELDORIA_SETTINGS_H
#define ELDORIA_SETTINGS_H

#include <stdbool.h>

/*
 * Modulo Settings
 * Padroes em config/settings.ini; preferencias do jogador (menu Opcoes)
 * em saves/settings.ini, que sobrepoe os padroes. Assim recompilar o
 * projeto (que recopia config/) nao apaga as escolhas do jogador.
 */

typedef struct Settings {
    int  window_width;
    int  window_height;
    bool fullscreen;
    bool vsync;
    int  music_volume;   /* 0..128 (escala do SDL_mixer) */
    int  sfx_volume;     /* 0..128 */
    bool show_debug;     /* overlay de depuracao (F3) */
} Settings;

void settings_set_defaults(Settings *s);

/* Le um arquivo chave=valor. Retorna false se nao existir. */
bool settings_load(Settings *s, const char *path);

/* Padroes -> config/settings.ini -> saves/settings.ini */
void settings_load_all(Settings *s);

/* Grava saves/settings.ini */
bool settings_save_user(const Settings *s);

#endif /* ELDORIA_SETTINGS_H */

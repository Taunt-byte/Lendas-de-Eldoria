#ifndef ELDORIA_SETTINGS_H
#define ELDORIA_SETTINGS_H

#include <stdbool.h>

/*
 * Modulo Settings
 * Configuracoes do jogador lidas de config/settings.ini (formato chave=valor).
 * Chaves desconhecidas sao ignoradas; valores ausentes ficam no padrao.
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

/* Retorna false se o arquivo nao existir; nesse caso os padroes continuam. */
bool settings_load(Settings *s, const char *path);

#endif /* ELDORIA_SETTINGS_H */

#ifndef ELDORIA_GAME_H
#define ELDORIA_GAME_H

#include <SDL.h>
#include <stdbool.h>

#include "settings.h"

/*
 * Modulo Game
 * Dono da janela, do renderer e do loop principal.
 * Usa passo de tempo FIXO para a logica (TICK_RATE vezes por segundo)
 * e renderiza o mais rapido possivel, interpolando entre ticks.
 */

#define GAME_TITLE      "Lendas de Eldoria"
#define GAME_VERSION    "0.1.0"

/* Resolucao interna em pixel art: 480x270 escala perfeito para 1080p (x4). */
#define VIRTUAL_WIDTH   480
#define VIRTUAL_HEIGHT  270
#define TILE_SIZE       16

#define TICK_RATE       60
#define MAX_FRAME_TIME  0.25   /* evita a "espiral da morte" apos travadas */

typedef struct Game {
    SDL_Window   *window;
    SDL_Renderer *renderer;
    Settings      settings;

    bool running;
    bool paused;
    bool audio_ok;

    double total_time;     /* segundos de logica simulados */
    Uint64 tick_count;

    /* Medicao de desempenho */
    int    fps;
    int    frame_counter;
    double fps_timer;

    /* --- TEMPORARIO (Etapa 1): quadrado de teste do loop ---
       Sera substituido pelo modulo Player na Etapa 2. */
    float test_x, test_y;
    float test_prev_x, test_prev_y;
} Game;

bool game_init(Game *game);
void game_run(Game *game);
void game_shutdown(Game *game);

#endif /* ELDORIA_GAME_H */

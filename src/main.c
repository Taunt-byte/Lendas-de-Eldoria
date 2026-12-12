/*
 * LENDAS DE ELDORIA
 * Ponto de entrada. Toda a logica fica no modulo Game.
 */
#include <SDL.h>

#include "game.h"

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    /* static: a struct Game e grande (mapa + mundo), melhor fora da pilha */
    static Game game;

    if (!game_init(&game)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, GAME_TITLE,
                                 "Falha ao iniciar o jogo.\n"
                                 "Verifique se as pastas assets/ e config/ estao ao lado do executavel.",
                                 NULL);
        game_shutdown(&game);
        return 1;
    }

    game_run(&game);
    game_shutdown(&game);
    return 0;
}

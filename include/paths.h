#ifndef ELDORIA_PATHS_H
#define ELDORIA_PATHS_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Modulo Paths
 * Resolve caminhos relativos a pasta do executavel, para que o jogo
 * encontre assets/, config/ e saves/ independente de onde foi aberto.
 */

/* Deve ser chamado depois de SDL_Init. */
bool paths_init(void);
void paths_shutdown(void);

/* Pasta do executavel, sempre terminando com separador. */
const char *paths_base(void);

/*
 * Monta "<base>/<relativo>" em out.
 * Retorna false se o buffer for pequeno demais.
 * Ex.: paths_build(buf, sizeof buf, "assets/sprites/heroi.png");
 */
bool paths_build(char *out, size_t out_size, const char *relative);

/* Cria a pasta "<base>/<relativo>" se ela ainda nao existir. */
bool paths_ensure_dir(const char *relative);

#endif /* ELDORIA_PATHS_H */

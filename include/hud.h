#ifndef ELDORIA_HUD_H
#define ELDORIA_HUD_H

#include "world.h"

/*
 * Modulo HUD
 * Informacoes sobrepostas ao jogo: vida, mana, experiencia, ouro,
 * missao acompanhada, nome do mapa, mensagens e barra do chefe.
 */

void hud_render(const World *w);

#endif /* ELDORIA_HUD_H */

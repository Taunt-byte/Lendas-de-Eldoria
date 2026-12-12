#ifndef ELDORIA_INPUT_H
#define ELDORIA_INPUT_H

#include <SDL.h>
#include <stdbool.h>

/*
 * Modulo Input
 * Traduz teclas fisicas em ACOES do jogo. O restante do codigo nunca
 * consulta teclas diretamente: pergunta por ACTION_ATTACK, ACTION_UP etc.
 *
 * "pressed"/"released" sao acumulados entre ticks de logica, entao nenhum
 * toque de tecla se perde mesmo quando um frame nao executa update.
 */

typedef enum InputAction {
    ACTION_UP = 0,
    ACTION_DOWN,
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_RUN,
    ACTION_ATTACK,
    ACTION_SKILL,       /* magia (bola de fogo) */
    ACTION_POTION,      /* pocao rapida */
    ACTION_INTERACT,
    ACTION_INVENTORY,
    ACTION_CONFIRM,
    ACTION_CANCEL,
    ACTION_PAUSE,
    ACTION_DEBUG,
    ACTION_FULLSCREEN,
    ACTION_COUNT
} InputAction;

void input_init(void);

/* Repassa cada evento do SDL_PollEvent para ca. */
void input_handle_event(const SDL_Event *event);

/* Tecla da acao esta segurada agora. */
bool input_down(InputAction action);

/* Acao foi pressionada desde o ultimo tick de logica. */
bool input_pressed(InputAction action);

/* Pressionada OU repetida pelo sistema (segurar a tecla) — para menus. */
bool input_nav(InputAction action);

/* Acao foi solta desde o ultimo tick de logica. */
bool input_released(InputAction action);

/* Chamar ao final de cada tick de logica para limpar pressed/released. */
void input_consume(void);

/* Remapeia uma acao (slot 0 = principal, 1 = alternativa). */
void input_bind(InputAction action, int slot, SDL_Scancode key);

const char *input_action_name(InputAction action);

/* Nome da tecla principal (ex.: "J") para mostrar na interface. */
const char *input_key_name(InputAction action);

#endif /* ELDORIA_INPUT_H */

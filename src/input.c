#include "input.h"

#define INPUT_BINDINGS_PER_ACTION 2

static SDL_Scancode s_bindings[ACTION_COUNT][INPUT_BINDINGS_PER_ACTION];
static bool s_pressed[ACTION_COUNT];
static bool s_repeated[ACTION_COUNT];
static bool s_released[ACTION_COUNT];

static const char *const s_action_names[ACTION_COUNT] = {
    "Cima", "Baixo", "Esquerda", "Direita", "Correr", "Atacar", "Magia",
    "Pocao", "Interagir", "Inventario", "Confirmar", "Cancelar", "Pausar",
    "Depuracao", "Tela cheia"
};

static bool action_valid(InputAction action)
{
    return (int)action >= 0 && (int)action < ACTION_COUNT;
}

void input_init(void)
{
    for (int a = 0; a < ACTION_COUNT; a++) {
        for (int s = 0; s < INPUT_BINDINGS_PER_ACTION; s++) {
            s_bindings[a][s] = SDL_SCANCODE_UNKNOWN;
        }
    }
    input_consume();

    /* Mapeamento padrao (scancode = posicao fisica, funciona em ABNT2 e US) */
    input_bind(ACTION_UP,         0, SDL_SCANCODE_W);
    input_bind(ACTION_UP,         1, SDL_SCANCODE_UP);
    input_bind(ACTION_DOWN,       0, SDL_SCANCODE_S);
    input_bind(ACTION_DOWN,       1, SDL_SCANCODE_DOWN);
    input_bind(ACTION_LEFT,       0, SDL_SCANCODE_A);
    input_bind(ACTION_LEFT,       1, SDL_SCANCODE_LEFT);
    input_bind(ACTION_RIGHT,      0, SDL_SCANCODE_D);
    input_bind(ACTION_RIGHT,      1, SDL_SCANCODE_RIGHT);
    input_bind(ACTION_RUN,        0, SDL_SCANCODE_LSHIFT);
    input_bind(ACTION_RUN,        1, SDL_SCANCODE_RSHIFT);
    input_bind(ACTION_ATTACK,     0, SDL_SCANCODE_J);
    input_bind(ACTION_ATTACK,     1, SDL_SCANCODE_SPACE);
    input_bind(ACTION_SKILL,      0, SDL_SCANCODE_K);
    input_bind(ACTION_POTION,     0, SDL_SCANCODE_Q);
    input_bind(ACTION_INTERACT,   0, SDL_SCANCODE_E);
    input_bind(ACTION_INVENTORY,  0, SDL_SCANCODE_I);
    input_bind(ACTION_INVENTORY,  1, SDL_SCANCODE_TAB);
    input_bind(ACTION_CONFIRM,    0, SDL_SCANCODE_RETURN);
    input_bind(ACTION_CONFIRM,    1, SDL_SCANCODE_E);
    input_bind(ACTION_CANCEL,     0, SDL_SCANCODE_ESCAPE);
    input_bind(ACTION_CANCEL,     1, SDL_SCANCODE_BACKSPACE);
    input_bind(ACTION_PAUSE,      0, SDL_SCANCODE_ESCAPE);
    input_bind(ACTION_PAUSE,      1, SDL_SCANCODE_P);
    input_bind(ACTION_DEBUG,      0, SDL_SCANCODE_F3);
    input_bind(ACTION_FULLSCREEN, 0, SDL_SCANCODE_F11);
}

void input_bind(InputAction action, int slot, SDL_Scancode key)
{
    if (!action_valid(action)) return;
    if (slot < 0 || slot >= INPUT_BINDINGS_PER_ACTION) return;
    s_bindings[action][slot] = key;
}

void input_handle_event(const SDL_Event *event)
{
    if (event->type != SDL_KEYDOWN && event->type != SDL_KEYUP) {
        return;
    }

    SDL_Scancode code = event->key.keysym.scancode;
    if (code == SDL_SCANCODE_UNKNOWN) {
        return;
    }

    for (int a = 0; a < ACTION_COUNT; a++) {
        for (int s = 0; s < INPUT_BINDINGS_PER_ACTION; s++) {
            if (s_bindings[a][s] != code) {
                continue;
            }
            if (event->type == SDL_KEYUP) {
                s_released[a] = true;
            } else if (event->key.repeat) {
                s_repeated[a] = true;   /* repeticao do SO: so conta em menus */
            } else {
                s_pressed[a] = true;
            }
        }
    }
}

bool input_down(InputAction action)
{
    if (!action_valid(action)) return false;
    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    for (int s = 0; s < INPUT_BINDINGS_PER_ACTION; s++) {
        SDL_Scancode code = s_bindings[action][s];
        if (code != SDL_SCANCODE_UNKNOWN && keys[code]) {
            return true;
        }
    }
    return false;
}

bool input_pressed(InputAction action)
{
    return action_valid(action) && s_pressed[action];
}

bool input_nav(InputAction action)
{
    return action_valid(action) && (s_pressed[action] || s_repeated[action]);
}

bool input_released(InputAction action)
{
    return action_valid(action) && s_released[action];
}

void input_consume(void)
{
    for (int a = 0; a < ACTION_COUNT; a++) {
        s_pressed[a]  = false;
        s_repeated[a] = false;
        s_released[a] = false;
    }
}

const char *input_action_name(InputAction action)
{
    return action_valid(action) ? s_action_names[action] : "?";
}

const char *input_key_name(InputAction action)
{
    if (!action_valid(action)) return "?";
    return SDL_GetScancodeName(s_bindings[action][0]);
}

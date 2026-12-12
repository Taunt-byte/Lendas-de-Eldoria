#ifndef ELDORIA_DIALOG_H
#define ELDORIA_DIALOG_H

#include <stdbool.h>

/*
 * Modulo Dialog
 * Caixa de dialogo com efeito maquina de escrever, varias falas
 * em sequencia, escolha opcional (Sim/Nao) no final e uma ACAO que o
 * World executa quando o dialogo fecha (aceitar missao, abrir loja...).
 */

#define DIALOG_MAX_LINES 8
#define DIALOG_LINE_LEN  256

typedef enum DialogAction {
    DLG_ACTION_NONE = 0,
    DLG_ACTION_ACCEPT_QUEST,     /* param = QuestId (so se escolher a opcao 0) */
    DLG_ACTION_COMPLETE_QUEST,   /* param = QuestId */
    DLG_ACTION_OPEN_SHOP,        /* param = ShopId */
    DLG_ACTION_HEAL
} DialogAction;

typedef struct Dialog {
    bool  active;
    char  speaker[48];
    char  lines[DIALOG_MAX_LINES][DIALOG_LINE_LEN];
    int   line_count;
    int   current;
    float chars_shown;
    float blip_timer;

    bool  has_choice;
    char  choices[2][24];
    int   choice;              /* opcao destacada / escolhida */
    bool  choosing;            /* exibindo as opcoes */

    DialogAction action;
    int   action_param;
    bool  just_closed;         /* fechou neste tick: World executa a acao */
} Dialog;

void dialog_begin(Dialog *d, const char *speaker);
void dialog_add_line(Dialog *d, const char *fmt, ...);
void dialog_set_choice(Dialog *d, const char *yes, const char *no);
void dialog_set_action(Dialog *d, DialogAction action, int param);

/* Processa entrada; chamar a cada tick enquanto active. */
void dialog_update(Dialog *d, float dt);

void dialog_render(const Dialog *d);

#endif /* ELDORIA_DIALOG_H */

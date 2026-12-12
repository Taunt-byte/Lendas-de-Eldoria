/* Joga a campanha inteira automaticamente usando a SDL falsa. */
#include <math.h>
#include <stdio.h>
#include "game.h"
#include "input.h"
#include "save.h"

extern int fake_missing_files, fake_textures_alive, fake_warnings, fake_errors, fake_draws, fake_sfx_played, fake_music_changes;
void fake_push_key(SDL_Scancode sc, int down);
void fake_set_base(const char *b);
void fake_trace_frame(const char *path); void fake_trace_end(void);

static Game g; static int fails = 0, checks = 0;
static void snap(const char *name) { char p[256]; snprintf(p, sizeof p, "frames/%s.txt", name); fake_trace_frame(p); game_render(&g, 1.0f); fake_trace_end(); }
#define CHECK(c, msg) do { checks++; if (c) printf("  ok   %s\n", msg); else { printf("  FALHOU %s  (linha %d)\n", msg, __LINE__); fails++; } } while (0)

static void tick(int n) {
    for (int i = 0; i < n; i++) {
        SDL_Event e; while (SDL_PollEvent(&e)) input_handle_event(&e);
        SDL_GetPerformanceCounter();   /* avanca o relogio falso */
        game_tick(&g, 1.0f / 60.0f);
        game_render(&g, 0.5f);
    }
}
static void press(SDL_Scancode k) { fake_push_key(k, 1); tick(1); fake_push_key(k, 0); tick(1); }
static void hold(SDL_Scancode k, int n) { fake_push_key(k, 1); tick(n); fake_push_key(k, 0); tick(1); }
static World *W(void) { return &g.world; }
static void finish_dialog(int choice_no) {
    for (int i = 0; i < 80 && W()->dialog.active; i++) {
        if (W()->dialog.choosing && choice_no) { press(SDL_SCANCODE_DOWN); choice_no = 0; }
        press(SDL_SCANCODE_RETURN);
    }
}
static Npc *find_npc(NpcType t) { for (int i = 0; i < MAX_NPCS; i++) if (W()->npcs[i].active && W()->npcs[i].type == t) return &W()->npcs[i]; return NULL; }
static void talk(NpcType t) {
    Npc *n = find_npc(t);
    if (!n) { printf("  (npc %d nao encontrado)\n", t); fails++; return; }
    int tx = (int)((n->x + NPC_HITBOX_W / 2) / TILE_SIZE), ty = (int)((n->y + 4) / TILE_SIZE);
    /* procura um tile livre adjacente */
    int dx[4] = {0, 0, -1, 1}, dy[4] = {1, -1, 0, 0}; Direction face[4] = {DIR_UP, DIR_DOWN, DIR_RIGHT, DIR_LEFT};
    for (int i = 0; i < 4; i++) {
        player_place(&W()->player, tx + dx[i], ty + dy[i], face[i]);
        Player *p = &W()->player;
        if (!world_collides(W(), p->x, p->y, PLAYER_HITBOX_W, PLAYER_HITBOX_H)) break;
    }
    press(SDL_SCANCODE_E);
}
static void heal(void) { W()->player.hp = W()->player.max_hp; W()->player.mp = W()->player.max_mp; }
static void goto_map(MapId m, int tx, int ty) { world_enter_map_tile(W(), m, tx, ty, DIR_DOWN); tick(2); }

static int kill_enemies(EnemyType type, int wanted) {
    int killed = 0;
    for (int it = 0; it < 400 && killed < wanted; it++) {
        Enemy *target = NULL;
        for (int i = 0; i < MAX_ENEMIES; i++) { Enemy *e = &W()->enemies[i]; if (e->active && e->type == type && e->state != ENEMY_DEAD) { target = e; break; } }
        if (!target) break;
        heal();
        Player *p = &W()->player;
        /* coloca o heroi a esquerda do inimigo olhando para a direita */
        player_place_pixels(p, target->x - 16, target->y + enemy_def(type)->hit_h - PLAYER_HITBOX_H, DIR_RIGHT);
        W()->player.invuln_timer = 0;
        press(SDL_SCANCODE_J); tick(22);
        if (target->state == ENEMY_DEAD || !target->active) { killed++; tick(30); }
    }
    return killed;
}
static void collect_pickups(void) {
    for (int i = 0; i < MAX_PICKUPS; i++) {
        Pickup *k = &W()->pickups[i];
        if (!k->active) continue;
        tick(40);
        player_place_pixels(&W()->player, k->x - PLAYER_HITBOX_W / 2, k->y - PLAYER_HITBOX_H / 2, DIR_DOWN);
        tick(3);
    }
}

int main(int argc, char **argv) {
    (void)argc;
    fake_set_base(argv[1]);
    printf("== Inicializacao\n");
    CHECK(game_init(&g), "game_init");
    CHECK(g.scene == SCENE_TITLE, "abre na tela de titulo");
    tick(30);
    snap("01_titulo");

    printf("== Novo jogo e introducao\n");
    press(SDL_SCANCODE_RETURN);
    CHECK(g.scene == SCENE_PLAYING, "Novo Jogo inicia a partida");
    CHECK(W()->map.id == MAP_VILLAGE && W()->map.width == 56, "vila carregada (56x40)");
    CHECK(W()->dialog.active, "dialogo de introducao aparece");
    tick(90); snap("02_intro");
    finish_dialog(0);
    CHECK(!W()->dialog.active, "introducao fecha");
    int npcs = 0; for (int i = 0; i < MAX_NPCS; i++) npcs += W()->npcs[i].active;
    CHECK(npcs == 8, "8 NPCs na vila");
    CHECK(W()->player.atk == 8 && W()->player.def == 3, "atributos iniciais com equipamento (ATQ 8, DEF 3)");
    tick(20); snap("03_vila");

    printf("== Movimento e colisao\n");
    float x0 = W()->player.x; hold(SDL_SCANCODE_D, 30);
    CHECK(W()->player.x > x0 + 20, "andar para a direita");
    player_place(&W()->player, 27, 15, DIR_UP); hold(SDL_SCANCODE_W, 40);
    CHECK(W()->player.y > 14 * TILE_SIZE, "poco bloqueia a passagem");
    hold(SDL_SCANCODE_LSHIFT, 1);

    printf("== Missoes na vila\n");
    talk(NPC_FARMER);
    CHECK(W()->dialog.active && W()->dialog.action == DLG_ACTION_ACCEPT_QUEST, "fazendeiro oferece missao");
    finish_dialog(0);
    CHECK(W()->quests.status[QUEST_SLIMES] == QUEST_ACTIVE, "missao das gosmas aceita");
    talk(NPC_HUNTER); finish_dialog(1);
    CHECK(W()->quests.status[QUEST_PELTS] == QUEST_NOT_STARTED, "recusar missao funciona");
    talk(NPC_HUNTER); finish_dialog(0);
    CHECK(W()->quests.status[QUEST_PELTS] == QUEST_ACTIVE, "missao das peles aceita");
    talk(NPC_ELDER); finish_dialog(0);
    CHECK(W()->quests.status[QUEST_CRYSTAL] == QUEST_ACTIVE, "missao do cristal aceita");
    talk(NPC_GUARD); finish_dialog(0);
    CHECK(W()->quests.status[QUEST_BATS] == QUEST_NOT_STARTED, "guarda so oferece morcegos apos as gosmas");

    printf("== Loja\n");
    int gold0 = W()->player.gold, pots0 = inventory_count(&W()->inventory, ITEM_POTION);
    talk(NPC_MERCHANT); finish_dialog(0); tick(1);
    CHECK(g.overlay == OVERLAY_SHOP, "mercadora abre a loja");
    snap("04_loja");
    press(SDL_SCANCODE_RETURN);
    CHECK(W()->player.gold == gold0 - 20 && inventory_count(&W()->inventory, ITEM_POTION) == pots0 + 1, "comprar pocao (-20 moedas)");
    press(SDL_SCANCODE_RETURN);
    CHECK(W()->player.gold == gold0 - 20, "nao compra sem moedas");
    press(SDL_SCANCODE_RIGHT); press(SDL_SCANCODE_RETURN);
    CHECK(W()->player.gold > gold0 - 20, "vender item");
    press(SDL_SCANCODE_ESCAPE);
    CHECK(g.overlay == OVERLAY_NONE, "fechar loja");

    printf("== Sacerdotisa\n");
    W()->player.hp = 5; talk(NPC_PRIESTESS); finish_dialog(0);
    CHECK(W()->player.hp == W()->player.max_hp, "sacerdotisa cura");

    printf("== Inventario\n");
    press(SDL_SCANCODE_I);
    CHECK(g.overlay == OVERLAY_INVENTORY, "I abre o inventario");
    snap("05_inventario");
    for (int t = 0; t < 4; t++) { press(SDL_SCANCODE_DOWN); press(SDL_SCANCODE_RIGHT); }
    press(SDL_SCANCODE_ESCAPE);
    CHECK(g.overlay == OVERLAY_NONE, "Esc fecha o inventario");

    printf("== Salvar (slot 1)\n");
    press(SDL_SCANCODE_ESCAPE);
    CHECK(g.overlay == OVERLAY_PAUSE, "Esc pausa");
    press(SDL_SCANCODE_DOWN); press(SDL_SCANCODE_DOWN); press(SDL_SCANCODE_RETURN);
    CHECK(g.overlay == OVERLAY_SLOTS && g.slots_saving, "abre tela de salvar");
    snap("06_salvar");
    press(SDL_SCANCODE_RETURN);
    SaveInfo info; CHECK(save_peek(0, &info) && info.level == 1, "slot 1 gravado");
    press(SDL_SCANCODE_ESCAPE);
    CHECK(g.overlay == OVERLAY_NONE, "volta ao jogo");

    printf("== Viagem para a floresta (warp)\n");
    player_place(&W()->player, 52, 19, DIR_RIGHT); W()->warp_armed = true;
    hold(SDL_SCANCODE_D, 60); tick(30);
    CHECK(W()->map.id == MAP_FOREST, "warp leva a Floresta Sombria");
    CHECK(!W()->transitioning, "fade de transicao termina");
    snap("07_floresta");
    int enemies = 0; for (int i = 0; i < MAX_ENEMIES; i++) enemies += W()->enemies[i].active;
    CHECK(enemies >= 18, "inimigos criados na floresta");

    printf("== Barreira do castelo\n");
    player_place(&W()->player, 68, 31, DIR_RIGHT); W()->warp_armed = true;
    hold(SDL_SCANCODE_D, 50);
    CHECK(W()->map.id == MAP_FOREST && !W()->transitioning, "barreira bloqueia sem o cristal");

    printf("== Combate: gosmas\n");
    int lvl0 = W()->player.level;
    int k = kill_enemies(ENEMY_SLIME, 5);
    CHECK(k == 5, "derrota 5 gosmas com a espada");
    CHECK(quest_goal_reached(&W()->quests, QUEST_SLIMES, &W()->inventory), "objetivo das gosmas cumprido");
    CHECK(W()->player.xp > 0 || W()->player.level > lvl0, "ganha experiencia");
    collect_pickups();

    printf("== Magia\n");
    heal(); int mp0 = W()->player.mp; tick(40); press(SDL_SCANCODE_K);
    int proj = 0; for (int i = 0; i < MAX_PROJECTILES; i++) proj += W()->combat.projectiles[i].active;
    CHECK(W()->player.mp == mp0 - SPELL_MP_COST && proj == 1, "bola de fogo gasta mana e cria projetil");
    tick(120);

    printf("== Lobos e peles\n");
    kill_enemies(ENEMY_WOLF, 6); collect_pickups();
    int pelts = inventory_count(&W()->inventory, ITEM_WOLF_PELT);
    printf("  (peles obtidas por drop: %d)\n", pelts);
    if (pelts < 3) inventory_add(&W()->inventory, ITEM_WOLF_PELT, 3 - pelts);
    kill_enemies(ENEMY_GOBLIN, 3);

    printf("== Pocao rapida\n");
    W()->player.hp = 10; int p0 = inventory_count(&W()->inventory, ITEM_POTION) + inventory_count(&W()->inventory, ITEM_HERB) + inventory_count(&W()->inventory, ITEM_HI_POTION);
    press(SDL_SCANCODE_Q);
    CHECK(W()->player.hp > 10 && inventory_count(&W()->inventory, ITEM_POTION) + inventory_count(&W()->inventory, ITEM_HERB) + inventory_count(&W()->inventory, ITEM_HI_POTION) == p0 - 1, "Q bebe uma pocao");

    printf("== Bau na floresta\n");
    player_place(&W()->player, 18, 12, DIR_UP); press(SDL_SCANCODE_E);
    CHECK(world_flag(W(), 2) && inventory_count(&W()->inventory, ITEM_HI_POTION) >= 2, "abre bau (super pocoes)");
    press(SDL_SCANCODE_E);
    CHECK(inventory_count(&W()->inventory, ITEM_HI_POTION) >= 2, "bau nao entrega duas vezes");

    printf("== Volta para a vila e entrega\n");
    player_place(&W()->player, 2, 25, DIR_LEFT); W()->warp_armed = true;
    hold(SDL_SCANCODE_A, 40); tick(30);
    CHECK(W()->map.id == MAP_VILLAGE, "warp oeste volta para a vila");
    int g1 = W()->player.gold;
    talk(NPC_FARMER); finish_dialog(0);
    CHECK(W()->quests.status[QUEST_SLIMES] == QUEST_DONE && W()->player.gold == g1 + 40, "entrega gosmas (+40 moedas)");
    talk(NPC_HUNTER); finish_dialog(0);
    CHECK(W()->quests.status[QUEST_PELTS] == QUEST_DONE && inventory_count(&W()->inventory, ITEM_WOLF_PELT) == (pelts > 3 ? pelts : 3) - 3, "entrega peles (3 removidas)");
    CHECK(inventory_count(&W()->inventory, ITEM_WOOD_SHIELD) == 1, "recebe escudo de recompensa");
    for (int s = 0; s < INVENTORY_SIZE; s++) if (W()->inventory.slots[s].item == ITEM_WOOD_SHIELD) world_use_item(W(), s);
    CHECK(W()->equipment.slots[EQUIP_SHIELD] == ITEM_WOOD_SHIELD, "equipar escudo pelo inventario");
    talk(NPC_GUARD); finish_dialog(0);
    CHECK(W()->quests.status[QUEST_BATS] == QUEST_ACTIVE, "missao dos morcegos aceita");

    printf("== Caverna\n");
    goto_map(MAP_FOREST, 36, 5); W()->warp_armed = true;
    hold(SDL_SCANCODE_W, 60); tick(30);
    CHECK(W()->map.id == MAP_CAVE, "entrada da caverna");
    CHECK(W()->map.ambient > 0, "caverna e escura");
    snap("08_caverna");
    k = kill_enemies(ENEMY_BAT, 6);
    CHECK(k >= 6 && quest_goal_reached(&W()->quests, QUEST_BATS, &W()->inventory), "derrota 6 morcegos");
    kill_enemies(ENEMY_SKELETON, 8);
    player_place(&W()->player, 48, 9, DIR_UP); press(SDL_SCANCODE_E);
    CHECK(inventory_count(&W()->inventory, ITEM_CRYSTAL) == 1, "pega o Cristal de Eldoria");

    printf("== Ancião: cristal\n");
    goto_map(MAP_VILLAGE, 27, 21);
    talk(NPC_GUARD); finish_dialog(0);
    CHECK(W()->quests.status[QUEST_BATS] == QUEST_DONE, "entrega morcegos");
    talk(NPC_ELDER); finish_dialog(0);
    CHECK(W()->quests.status[QUEST_CRYSTAL] == QUEST_DONE && inventory_count(&W()->inventory, ITEM_CRYSTAL) == 0, "entrega o cristal");
    CHECK(W()->quests.status[QUEST_DARK_KING] == QUEST_ACTIVE, "missao final ativa automaticamente");

    printf("== Castelo e chefe\n");
    goto_map(MAP_FOREST, 68, 31); W()->warp_armed = true;
    hold(SDL_SCANCODE_D, 50); tick(30);
    CHECK(W()->map.id == MAP_CASTLE, "barreira aberta: entra no castelo");
    CHECK(W()->boss != NULL && W()->boss->state == ENEMY_SLEEP, "Rei Sombrio dormindo no trono");
    player_place(&W()->player, 4, 12, DIR_UP); press(SDL_SCANCODE_E);
    CHECK(inventory_count(&W()->inventory, ITEM_LEGEND_SWORD) == 1, "Lamina de Eldoria no bau");
    Enemy *boss = W()->boss;
    W()->player.base_atk = 70; W()->player.base_max_hp = 900; world_refresh_stats(W()); heal();
    player_place(&W()->player, 22, 12, DIR_UP); tick(30);
    CHECK(W()->boss_awake, "chefe acorda quando o heroi se aproxima");
    tick(150); snap("09_chefe");
    tick(240);
    int orbs = 0; for (int i = 0; i < MAX_PROJECTILES; i++) orbs += W()->combat.projectiles[i].active && W()->combat.projectiles[i].hostile;
    printf("  (vida do heroi apos 4s de luta: %d/%d, orbes no ar: %d)\n", W()->player.hp, W()->player.max_hp, orbs);
    CHECK(W()->player.hp < W()->player.max_hp, "chefe causa dano (orbes/investida)");
    for (int it = 0; it < 300 && boss->active && boss->state != ENEMY_DEAD; it++) {
        heal(); W()->player.invuln_timer = 1;
        player_place_pixels(&W()->player, boss->x - 18, boss->y + 4, DIR_RIGHT);
        press(SDL_SCANCODE_J); tick(22);
    }
    CHECK(world_flag(W(), FLAG_BOSS_DEFEATED), "Rei Sombrio derrotado");
    CHECK(quest_goal_reached(&W()->quests, QUEST_DARK_KING, &W()->inventory), "objetivo final cumprido");
    tick(60);

    printf("== Save/Load com progresso\n");
    CHECK(save_write(W(), 1), "salvar no slot 2");
    int lvl = W()->player.level, gold = W()->player.gold;
    CHECK(save_read(W(), 1), "carregar slot 2");
    CHECK(W()->map.id == MAP_CASTLE && W()->player.level == lvl && W()->player.gold == gold, "mapa, nivel e moedas restaurados");
    CHECK(world_flag(W(), FLAG_BOSS_DEFEATED) && W()->boss == NULL, "chefe continua derrotado apos carregar");
    CHECK(W()->quests.status[QUEST_CRYSTAL] == QUEST_DONE, "missoes restauradas");
    CHECK(save_latest_slot() >= 0, "slot salvo detectado");

    printf("== Vitoria\n");
    goto_map(MAP_VILLAGE, 27, 21);
    talk(NPC_ELDER); finish_dialog(0); tick(2);
    CHECK(g.scene == SCENE_VICTORY, "falar com o Anciao leva a tela de vitoria");
    tick(300); snap("10_vitoria");
    tick(400); press(SDL_SCANCODE_RETURN);
    CHECK(g.scene == SCENE_TITLE, "creditos voltam ao titulo");

    printf("== Carregar pelo titulo\n");
    press(SDL_SCANCODE_DOWN); press(SDL_SCANCODE_RETURN);
    CHECK(g.overlay == OVERLAY_SLOTS, "Carregar Jogo abre os slots");
    press(SDL_SCANCODE_RETURN);
    CHECK(g.scene == SCENE_PLAYING && W()->map.id == MAP_VILLAGE, "slot 1 carregado (vila)");

    printf("== Game over e renascer\n");
    goto_map(MAP_FOREST, 20, 38);
    W()->player.hp = 1;
    for (int i = 0; i < MAX_ENEMIES; i++) { Enemy *e = &W()->enemies[i]; if (e->active && e->type == ENEMY_SLIME) { player_place_pixels(&W()->player, e->x, e->y, DIR_DOWN); break; } }
    W()->player.invuln_timer = 0; tick(300);
    CHECK(g.scene == SCENE_GAME_OVER, "morrer leva ao game over");
    tick(60); snap("11_gameover");
    tick(60); press(SDL_SCANCODE_RETURN);
    CHECK(g.scene == SCENE_PLAYING && W()->map.id == MAP_VILLAGE && W()->player.hp == W()->player.max_hp, "renasce na vila com vida cheia");

    printf("== Opcoes\n");
    press(SDL_SCANCODE_ESCAPE); for (int i = 0; i < 4; i++) { press(SDL_SCANCODE_DOWN); } press(SDL_SCANCODE_RETURN);
    CHECK(g.overlay == OVERLAY_OPTIONS, "abre opcoes pela pausa");
    snap("12_opcoes");
    int vol = g.settings.music_volume; press(SDL_SCANCODE_LEFT);
    CHECK(g.settings.music_volume == vol - 16, "ajusta volume da musica");
    press(SDL_SCANCODE_ESCAPE);
    CHECK(g.overlay == OVERLAY_PAUSE, "volta para a pausa");
    press(SDL_SCANCODE_DOWN); press(SDL_SCANCODE_RETURN);
    CHECK(g.scene == SCENE_TITLE, "Menu Principal volta ao titulo");

    printf("== Encerramento\n");
    game_shutdown(&g);
    CHECK(fake_textures_alive == 0, "nenhuma textura vazada");
    CHECK(fake_missing_files == 0, "nenhum arquivo de asset faltando");
    CHECK(fake_errors == 0, "nenhum erro logado");
    printf("\nwarnings=%d draws=%d sons=%d trocas_de_musica=%d\n", fake_warnings, fake_draws, fake_sfx_played, fake_music_changes);
    printf("RESULTADO: %d/%d verificacoes OK\n", checks - fails, checks);
    return fails ? 1 : 0;
}

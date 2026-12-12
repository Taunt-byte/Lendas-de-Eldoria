#include "game.h"

#include <SDL_image.h>
#include <SDL_ttf.h>
#include <stdio.h>
#include <time.h>

#include "audio.h"
#include "hud.h"
#include "input.h"
#include "paths.h"
#include "render.h"
#include "save.h"
#include "text.h"

#define MAX_FRAME_TIME 0.25

/* ------------------------------------------------------------------ */
/* Inicializacao                                                       */
/* ------------------------------------------------------------------ */

static bool create_window(Game *game)
{
    Uint32 flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    if (game->settings.fullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;

    game->window = SDL_CreateWindow(GAME_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                    game->settings.window_width, game->settings.window_height, flags);
    if (game->window == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateWindow: %s", SDL_GetError());
        return false;
    }
    SDL_SetWindowMinimumSize(game->window, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");   /* pixel art sem borrar */

    Uint32 rflags = SDL_RENDERER_ACCELERATED | SDL_RENDERER_TARGETTEXTURE;
    if (game->settings.vsync) rflags |= SDL_RENDERER_PRESENTVSYNC;
    game->renderer = SDL_CreateRenderer(game->window, -1, rflags);
    if (game->renderer == NULL) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Renderer acelerado falhou (%s); usando software",
                    SDL_GetError());
        game->renderer = SDL_CreateRenderer(game->window, -1, SDL_RENDERER_SOFTWARE);
        if (game->renderer == NULL) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateRenderer: %s", SDL_GetError());
            return false;
        }
    }
    SDL_RenderSetLogicalSize(game->renderer, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    SDL_RenderSetIntegerScale(game->renderer, SDL_TRUE);
    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
    return true;
}

static void go_to_title(Game *game)
{
    game->scene = SCENE_TITLE;
    game->overlay = OVERLAY_NONE;
    menu_reset(&game->menu);
    audio_play_music(MUSIC_TITLE, true);
}

bool game_init(Game *game)
{
    SDL_memset(game, 0, sizeof *game);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Init: %s", SDL_GetError());
        return false;
    }
    int img_flags = IMG_INIT_PNG;
    if ((IMG_Init(img_flags) & img_flags) != img_flags) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "IMG_Init: %s", IMG_GetError());
        return false;
    }
    if (TTF_Init() != 0) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "TTF_Init: %s", TTF_GetError());
        return false;
    }

    srand((unsigned)time(NULL));
    paths_init();
    paths_ensure_dir("saves");
    settings_load_all(&game->settings);
    SDL_Log("%s v%s | pasta: %s", GAME_TITLE, GAME_VERSION, paths_base());

    if (!create_window(game)) return false;
    if (!render_init(game->renderer)) return false;
    if (!text_init()) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Fontes nao encontradas em assets/fonts");
        return false;
    }
    audio_init(game->settings.music_volume, game->settings.sfx_volume);
    input_init();

    game->running = true;
    go_to_title(game);
    return true;
}

void game_shutdown(Game *game)
{
    world_free_resources();
    text_shutdown();
    render_shutdown();
    audio_shutdown();
    if (game->renderer != NULL) SDL_DestroyRenderer(game->renderer);
    if (game->window != NULL) SDL_DestroyWindow(game->window);
    game->renderer = NULL;
    game->window = NULL;
    TTF_Quit();
    IMG_Quit();
    paths_shutdown();
    SDL_Quit();
}

/* ------------------------------------------------------------------ */
/* Acoes compartilhadas                                                */
/* ------------------------------------------------------------------ */

static void apply_fullscreen(Game *game)
{
    SDL_SetWindowFullscreen(game->window, game->settings.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

static void open_sub(Game *game, Overlay sub, Overlay return_to, bool saving)
{
    game->return_overlay = return_to;
    game->overlay = sub;
    game->slots_saving = saving;
    menu_reset(&game->sub_menu);
}

static void start_playing(Game *game)
{
    game->scene = SCENE_PLAYING;
    game->overlay = OVERLAY_NONE;
}

static void respawn_in_village(Game *game)
{
    World *w = &game->world;
    w->player.gold -= w->player.gold / 4;
    player_revive(&w->player);
    w->death_timer = 0.0f;
    w->request = REQUEST_NONE;
    world_enter_map_tile(w, MAP_VILLAGE, 27, 21, DIR_DOWN);
    world_toast(w, COLOR_WHITE, "A Sacerdotisa Elena cuidou de suas feridas.");
    start_playing(game);
}

/* ------------------------------------------------------------------ */
/* Atualizacao por cena                                                */
/* ------------------------------------------------------------------ */

/* Slots e opcoes podem estar abertos sobre qualquer cena. Retorna true se trataram o tick. */
static bool update_sub_overlays(Game *game, float dt)
{
    if (game->overlay == OVERLAY_OPTIONS) {
        bool fs_changed = false;
        if (menu_options_update(&game->sub_menu, &game->settings, &fs_changed, dt)) {
            game->overlay = game->return_overlay;
        }
        if (fs_changed) apply_fullscreen(game);
        return true;
    }
    if (game->overlay == OVERLAY_SLOTS) {
        int slot = menu_slots_update(&game->sub_menu, game->slots_saving, dt);
        if (slot == MENU_CANCEL) {
            game->overlay = game->return_overlay;
        } else if (slot >= 0) {
            if (game->slots_saving) {
                if (save_write(&game->world, slot)) {
                    world_toast(&game->world, COLOR_GREEN, "Jogo salvo no espaço %d.", slot + 1);
                } else {
                    world_toast(&game->world, COLOR_RED, "Erro ao salvar!");
                }
                game->overlay = game->return_overlay;
            } else if (save_read(&game->world, slot)) {
                world_toast(&game->world, COLOR_GREEN, "Jogo carregado.");
                start_playing(game);
            } else {
                audio_play_sfx(SFX_ERROR);
            }
        }
        return true;
    }
    return false;
}

static void update_title(Game *game, float dt)
{
    bool enabled[TITLE_COUNT];
    menu_title_enabled(enabled);
    int choice = menu_list_update(&game->menu, TITLE_COUNT, enabled, dt);
    switch (choice) {
    case TITLE_NEW:
        world_new_game(&game->world);
        start_playing(game);
        break;
    case TITLE_LOAD:
        open_sub(game, OVERLAY_SLOTS, OVERLAY_NONE, false);
        break;
    case TITLE_OPTIONS:
        open_sub(game, OVERLAY_OPTIONS, OVERLAY_NONE, false);
        break;
    case TITLE_QUIT:
        game->running = false;
        break;
    default:
        break;
    }
}

static void update_pause(Game *game, float dt)
{
    int choice = menu_list_update(&game->menu, PAUSE_COUNT, NULL, dt);
    if (input_pressed(ACTION_PAUSE) && choice == MENU_NONE) choice = MENU_CANCEL;
    switch (choice) {
    case MENU_CANCEL:
    case PAUSE_RESUME:
        game->overlay = OVERLAY_NONE;
        break;
    case PAUSE_INVENTORY:
        inventory_ui_open(&game->inv_ui);
        game->overlay = OVERLAY_INVENTORY;
        break;
    case PAUSE_SAVE:
        open_sub(game, OVERLAY_SLOTS, OVERLAY_PAUSE, true);
        break;
    case PAUSE_LOAD:
        open_sub(game, OVERLAY_SLOTS, OVERLAY_PAUSE, false);
        break;
    case PAUSE_OPTIONS:
        open_sub(game, OVERLAY_OPTIONS, OVERLAY_PAUSE, false);
        break;
    case PAUSE_TITLE:
        go_to_title(game);
        break;
    default:
        break;
    }
}

static void update_playing(Game *game, float dt)
{
    World *w = &game->world;

    switch (game->overlay) {
    case OVERLAY_PAUSE:
        update_pause(game, dt);
        return;
    case OVERLAY_INVENTORY:
        if (inventory_ui_update(&game->inv_ui, w)) game->overlay = OVERLAY_NONE;
        return;
    case OVERLAY_SHOP:
        if (shop_update(&game->shop, w)) game->overlay = OVERLAY_NONE;
        return;
    default:
        break;
    }

    bool can_open_menu = !w->dialog.active && !w->transitioning && w->player.state != PLAYER_DEAD;
    if (can_open_menu && input_pressed(ACTION_PAUSE)) {
        menu_reset(&game->menu);
        game->overlay = OVERLAY_PAUSE;
        audio_play_sfx(SFX_MENU_SELECT);
        return;
    }
    if (can_open_menu && input_pressed(ACTION_INVENTORY)) {
        inventory_ui_open(&game->inv_ui);
        game->overlay = OVERLAY_INVENTORY;
        audio_play_sfx(SFX_MENU_SELECT);
        return;
    }

    world_update(w, dt);

    /* musica: tema do chefe durante a batalha */
    MusicId music = w->boss_awake ? MUSIC_BOSS : w->map.music;
    if (!w->transitioning) audio_play_music(music, true);

    int param = 0;
    switch (world_take_request(w, &param)) {
    case REQUEST_SHOP:
        shop_open(&game->shop, (ShopId)param);
        game->overlay = OVERLAY_SHOP;
        break;
    case REQUEST_GAME_OVER:
        game->scene = SCENE_GAME_OVER;
        menu_reset(&game->menu);
        audio_stop_music();
        break;
    case REQUEST_VICTORY:
        game->scene = SCENE_VICTORY;
        menu_reset(&game->menu);
        audio_play_music(MUSIC_VICTORY, false);
        break;
    default:
        break;
    }
}

static void update_game_over(Game *game, float dt)
{
    if (game->menu.time < 0.8f) {
        game->menu.time += dt;
        return;
    }
    bool enabled[GAMEOVER_COUNT] = { true, save_latest_slot() >= 0, true };
    int choice = menu_list_update(&game->menu, GAMEOVER_COUNT, enabled, dt);
    switch (choice) {
    case GAMEOVER_RESPAWN: respawn_in_village(game); break;
    case GAMEOVER_LOAD:    open_sub(game, OVERLAY_SLOTS, OVERLAY_NONE, false); break;
    case GAMEOVER_TITLE:   go_to_title(game); break;
    default: break;
    }
}

static void update_victory(Game *game, float dt)
{
    game->menu.time += dt;
    if (game->menu.time > 6.0f && (input_pressed(ACTION_CONFIRM) || input_pressed(ACTION_CANCEL))) {
        go_to_title(game);
    }
}

void game_tick(Game *game, float dt)
{
    /* comandos globais */
    if (input_pressed(ACTION_FULLSCREEN)) {
        game->settings.fullscreen = !game->settings.fullscreen;
        apply_fullscreen(game);
    }
    if (input_pressed(ACTION_DEBUG)) {
        game->settings.show_debug = !game->settings.show_debug;
    }

    if (!update_sub_overlays(game, dt)) {
        switch (game->scene) {
        case SCENE_TITLE:     update_title(game, dt); break;
        case SCENE_PLAYING:   update_playing(game, dt); break;
        case SCENE_GAME_OVER: update_game_over(game, dt); break;
        case SCENE_VICTORY:   update_victory(game, dt); break;
        }
    }
    input_consume();
}

/* ------------------------------------------------------------------ */
/* Renderizacao                                                        */
/* ------------------------------------------------------------------ */

static void render_debug(const Game *game)
{
    char buf[96];
    SDL_snprintf(buf, sizeof buf, "%d FPS", game->fps);
    text_draw_shadow(FONT_SMALL, buf, VIRTUAL_WIDTH - 4, VIRTUAL_HEIGHT - 22, COLOR_GREEN, ALIGN_RIGHT);
    if (game->scene == SCENE_PLAYING) {
        const Player *p = &game->world.player;
        SDL_snprintf(buf, sizeof buf, "%s  tile %d,%d", map_key(game->world.map.id),
                     (int)(p->x / TILE_SIZE), (int)(p->y / TILE_SIZE));
        text_draw_shadow(FONT_SMALL, buf, VIRTUAL_WIDTH - 4, VIRTUAL_HEIGHT - 32, COLOR_GREEN, ALIGN_RIGHT);
    }
}

void game_render(Game *game, float alpha)
{
    text_begin_frame();
    SDL_SetRenderDrawColor(game->renderer, 8, 6, 14, 255);
    SDL_RenderClear(game->renderer);

    World *w = &game->world;
    switch (game->scene) {
    case SCENE_TITLE:
        menu_render_title(&game->menu);
        break;
    case SCENE_PLAYING:
        world_render(w, alpha);
        hud_render(w);
        dialog_render(&w->dialog);
        world_render_fade(w);
        if (game->overlay == OVERLAY_PAUSE ||
            ((game->overlay == OVERLAY_SLOTS || game->overlay == OVERLAY_OPTIONS) &&
             game->return_overlay == OVERLAY_PAUSE)) {
            menu_render_pause(&game->menu);
        }
        if (game->overlay == OVERLAY_INVENTORY) inventory_ui_render(&game->inv_ui, w);
        if (game->overlay == OVERLAY_SHOP) shop_render(&game->shop, w);
        break;
    case SCENE_GAME_OVER:
        world_render(w, 1.0f);
        menu_render_game_over(&game->menu);
        break;
    case SCENE_VICTORY:
        menu_render_victory(&game->menu, w);
        break;
    }

    if (game->overlay == OVERLAY_SLOTS) menu_render_slots(&game->sub_menu, game->slots_saving);
    if (game->overlay == OVERLAY_OPTIONS) menu_render_options(&game->sub_menu, &game->settings);
    if (game->settings.show_debug) render_debug(game);

    SDL_RenderPresent(game->renderer);
}

/* ------------------------------------------------------------------ */
/* Loop principal                                                      */
/* ------------------------------------------------------------------ */

static void process_events(Game *game)
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            game->running = false;
        } else if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            /* pausa automatica ao trocar de janela */
            if (game->scene == SCENE_PLAYING && game->overlay == OVERLAY_NONE &&
                !game->world.dialog.active && game->world.player.state != PLAYER_DEAD) {
                menu_reset(&game->menu);
                game->overlay = OVERLAY_PAUSE;
            }
        }
        input_handle_event(&event);
    }
}

void game_run(Game *game)
{
    const double dt = 1.0 / TICK_RATE;
    const double freq = (double)SDL_GetPerformanceFrequency();
    Uint64 previous = SDL_GetPerformanceCounter();
    double accumulator = 0.0;

    while (game->running) {
        Uint64 now = SDL_GetPerformanceCounter();
        double frame_time = (double)(now - previous) / freq;
        previous = now;
        if (frame_time > MAX_FRAME_TIME) frame_time = MAX_FRAME_TIME;
        accumulator += frame_time;

        process_events(game);
        while (accumulator >= dt && game->running) {
            game_tick(game, (float)dt);
            accumulator -= dt;
        }
        game_render(game, (float)(accumulator / dt));

        game->frame_counter++;
        game->fps_timer += frame_time;
        if (game->fps_timer >= 1.0) {
            game->fps = game->frame_counter;
            game->frame_counter = 0;
            game->fps_timer -= 1.0;
        }
        if (!game->settings.vsync) SDL_Delay(1);
    }
}

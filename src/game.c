#include "game.h"

#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#include <stdio.h>

#include "input.h"
#include "paths.h"

/* Velocidades do quadrado de teste, em pixels virtuais por segundo */
#define TEST_WALK_SPEED  80.0f
#define TEST_RUN_SPEED  140.0f
#define TEST_SIZE        12

/* ------------------------------------------------------------------ */
/* Inicializacao                                                       */
/* ------------------------------------------------------------------ */

static bool init_sdl_subsystems(Game *game)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER |
                 SDL_INIT_GAMECONTROLLER) != 0) {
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

    /* Audio e opcional: o jogo roda mudo se nao houver dispositivo de som */
    Mix_Init(MIX_INIT_OGG | MIX_INIT_MP3);
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) != 0) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                    "Audio indisponivel (%s). Seguindo sem som.", Mix_GetError());
        game->audio_ok = false;
    } else {
        Mix_AllocateChannels(16);
        Mix_VolumeMusic(game->settings.music_volume);
        Mix_Volume(-1, game->settings.sfx_volume);
        game->audio_ok = true;
    }
    return true;
}

static bool create_window_and_renderer(Game *game)
{
    Uint32 window_flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    if (game->settings.fullscreen) {
        window_flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    }

    game->window = SDL_CreateWindow(GAME_TITLE,
                                    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                    game->settings.window_width,
                                    game->settings.window_height,
                                    window_flags);
    if (game->window == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateWindow: %s", SDL_GetError());
        return false;
    }
    SDL_SetWindowMinimumSize(game->window, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);

    /* Pixel art: sem filtro de suavizacao ao escalar */
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    Uint32 renderer_flags = SDL_RENDERER_ACCELERATED | SDL_RENDERER_TARGETTEXTURE;
    if (game->settings.vsync) {
        renderer_flags |= SDL_RENDERER_PRESENTVSYNC;
    }

    game->renderer = SDL_CreateRenderer(game->window, -1, renderer_flags);
    if (game->renderer == NULL) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                    "Renderer acelerado falhou (%s). Tentando software.", SDL_GetError());
        game->renderer = SDL_CreateRenderer(game->window, -1, SDL_RENDERER_SOFTWARE);
        if (game->renderer == NULL) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateRenderer: %s", SDL_GetError());
            return false;
        }
    }

    /* Tudo e desenhado em 480x270 e escalado em multiplos inteiros */
    SDL_RenderSetLogicalSize(game->renderer, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    SDL_RenderSetIntegerScale(game->renderer, SDL_TRUE);
    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);

    SDL_RendererInfo info;
    if (SDL_GetRendererInfo(game->renderer, &info) == 0) {
        SDL_Log("Renderer: %s", info.name);
    }
    return true;
}

bool game_init(Game *game)
{
    SDL_memset(game, 0, sizeof *game);
    settings_set_defaults(&game->settings);

    if (!init_sdl_subsystems(game)) {
        return false;
    }

    paths_init();
    SDL_Log("%s v%s | pasta base: %s", GAME_TITLE, GAME_VERSION, paths_base());

    char settings_path[512];
    if (paths_build(settings_path, sizeof settings_path, "config/settings.ini")) {
        settings_load(&game->settings, settings_path);
    }
    if (game->audio_ok) {
        Mix_VolumeMusic(game->settings.music_volume);
        Mix_Volume(-1, game->settings.sfx_volume);
    }

    if (!create_window_and_renderer(game)) {
        return false;
    }

    input_init();

    game->test_x = (VIRTUAL_WIDTH - TEST_SIZE) / 2.0f;
    game->test_y = (VIRTUAL_HEIGHT - TEST_SIZE) / 2.0f;
    game->test_prev_x = game->test_x;
    game->test_prev_y = game->test_y;

    game->running = true;
    return true;
}

/* ------------------------------------------------------------------ */
/* Eventos                                                             */
/* ------------------------------------------------------------------ */

static void toggle_fullscreen(Game *game)
{
    game->settings.fullscreen = !game->settings.fullscreen;
    SDL_SetWindowFullscreen(game->window,
                            game->settings.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

static void process_events(Game *game)
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_QUIT:
            game->running = false;
            break;

        case SDL_WINDOWEVENT:
            /* Pausa automaticamente ao perder o foco */
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                game->paused = true;
            }
            break;

        default:
            break;
        }
        input_handle_event(&event);
    }
}

/* ------------------------------------------------------------------ */
/* Logica (passo fixo)                                                 */
/* ------------------------------------------------------------------ */

static void update_test_square(Game *game, float dt)
{
    float dx = 0.0f, dy = 0.0f;
    if (input_down(ACTION_LEFT))  dx -= 1.0f;
    if (input_down(ACTION_RIGHT)) dx += 1.0f;
    if (input_down(ACTION_UP))    dy -= 1.0f;
    if (input_down(ACTION_DOWN))  dy += 1.0f;

    /* Normaliza a diagonal para nao andar mais rapido */
    if (dx != 0.0f && dy != 0.0f) {
        dx *= 0.70710678f;
        dy *= 0.70710678f;
    }

    float speed = input_down(ACTION_RUN) ? TEST_RUN_SPEED : TEST_WALK_SPEED;
    game->test_x += dx * speed * dt;
    game->test_y += dy * speed * dt;

    /* Mantem dentro da tela */
    if (game->test_x < 0) game->test_x = 0;
    if (game->test_y < 0) game->test_y = 0;
    if (game->test_x > VIRTUAL_WIDTH - TEST_SIZE)  game->test_x = VIRTUAL_WIDTH - TEST_SIZE;
    if (game->test_y > VIRTUAL_HEIGHT - TEST_SIZE) game->test_y = VIRTUAL_HEIGHT - TEST_SIZE;
}

static void game_update(Game *game, double dt)
{
    /* Comandos globais funcionam mesmo pausado */
    if (input_pressed(ACTION_FULLSCREEN)) {
        toggle_fullscreen(game);
    }
    if (input_pressed(ACTION_DEBUG)) {
        game->settings.show_debug = !game->settings.show_debug;
        if (!game->settings.show_debug) {
            SDL_SetWindowTitle(game->window, GAME_TITLE);
        }
    }
    if (input_pressed(ACTION_PAUSE)) {
        game->paused = !game->paused;
    }

    /* Guarda a posicao anterior para interpolar na renderizacao */
    game->test_prev_x = game->test_x;
    game->test_prev_y = game->test_y;

    if (game->paused) {
        return;
    }

    update_test_square(game, (float)dt);

    game->total_time += dt;
    game->tick_count++;
}

/* ------------------------------------------------------------------ */
/* Renderizacao                                                        */
/* ------------------------------------------------------------------ */

static void render_test_ground(Game *game)
{
    /* Padrao xadrez de tiles 16x16 so para visualizar escala e movimento */
    for (int ty = 0; ty < VIRTUAL_HEIGHT / TILE_SIZE + 1; ty++) {
        for (int tx = 0; tx < VIRTUAL_WIDTH / TILE_SIZE; tx++) {
            if ((tx + ty) % 2 == 0) {
                SDL_SetRenderDrawColor(game->renderer, 58, 110, 64, 255);
            } else {
                SDL_SetRenderDrawColor(game->renderer, 66, 122, 70, 255);
            }
            SDL_Rect tile = { tx * TILE_SIZE, ty * TILE_SIZE, TILE_SIZE, TILE_SIZE };
            SDL_RenderFillRect(game->renderer, &tile);
        }
    }

    if (game->settings.show_debug) {
        SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 60);
        for (int x = 0; x <= VIRTUAL_WIDTH; x += TILE_SIZE) {
            SDL_RenderDrawLine(game->renderer, x, 0, x, VIRTUAL_HEIGHT);
        }
        for (int y = 0; y <= VIRTUAL_HEIGHT; y += TILE_SIZE) {
            SDL_RenderDrawLine(game->renderer, 0, y, VIRTUAL_WIDTH, y);
        }
    }
}

static void render_test_square(Game *game, float alpha)
{
    /* Interpolacao entre o tick anterior e o atual: movimento suave
       mesmo com monitor de 144 Hz e logica a 60 Hz */
    float x = game->test_prev_x + (game->test_x - game->test_prev_x) * alpha;
    float y = game->test_prev_y + (game->test_y - game->test_prev_y) * alpha;

    SDL_Rect shadow = { (int)x + 1, (int)y + TEST_SIZE - 2, TEST_SIZE, 3 };
    SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 80);
    SDL_RenderFillRect(game->renderer, &shadow);

    SDL_Rect body = { (int)x, (int)y, TEST_SIZE, TEST_SIZE };
    SDL_SetRenderDrawColor(game->renderer, 230, 196, 92, 255);
    SDL_RenderFillRect(game->renderer, &body);
    SDL_SetRenderDrawColor(game->renderer, 60, 40, 20, 255);
    SDL_RenderDrawRect(game->renderer, &body);
}

static void render_pause_overlay(Game *game)
{
    SDL_Rect full = { 0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT };
    SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 140);
    SDL_RenderFillRect(game->renderer, &full);

    /* Simbolo de pausa (duas barras) ate termos texto na etapa de UI */
    SDL_SetRenderDrawColor(game->renderer, 240, 240, 240, 255);
    SDL_Rect bar_left  = { VIRTUAL_WIDTH / 2 - 10, VIRTUAL_HEIGHT / 2 - 12, 7, 24 };
    SDL_Rect bar_right = { VIRTUAL_WIDTH / 2 + 3,  VIRTUAL_HEIGHT / 2 - 12, 7, 24 };
    SDL_RenderFillRect(game->renderer, &bar_left);
    SDL_RenderFillRect(game->renderer, &bar_right);
}

static void game_render(Game *game, float alpha)
{
    /* Cor das "bordas" fora da area logica (letterbox) */
    SDL_SetRenderDrawColor(game->renderer, 12, 10, 18, 255);
    SDL_RenderClear(game->renderer);

    render_test_ground(game);
    render_test_square(game, game->paused ? 1.0f : alpha);

    if (game->paused) {
        render_pause_overlay(game);
    }

    SDL_RenderPresent(game->renderer);
}

/* ------------------------------------------------------------------ */
/* Loop principal                                                      */
/* ------------------------------------------------------------------ */

static void update_fps_counter(Game *game, double frame_time)
{
    game->frame_counter++;
    game->fps_timer += frame_time;
    if (game->fps_timer >= 1.0) {
        game->fps = game->frame_counter;
        game->frame_counter = 0;
        game->fps_timer -= 1.0;

        if (game->settings.show_debug) {
            char title[128];
            SDL_snprintf(title, sizeof title, "%s | %d FPS | tick %llu",
                         GAME_TITLE, game->fps, (unsigned long long)game->tick_count);
            SDL_SetWindowTitle(game->window, title);
        }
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

        if (frame_time > MAX_FRAME_TIME) {
            frame_time = MAX_FRAME_TIME;
        }
        accumulator += frame_time;

        process_events(game);

        while (accumulator >= dt) {
            game_update(game, dt);
            input_consume();
            accumulator -= dt;
        }

        game_render(game, (float)(accumulator / dt));
        update_fps_counter(game, frame_time);

        /* Sem VSync, evita usar 100% de CPU */
        if (!game->settings.vsync) {
            SDL_Delay(1);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Encerramento                                                        */
/* ------------------------------------------------------------------ */

void game_shutdown(Game *game)
{
    if (game->renderer != NULL) {
        SDL_DestroyRenderer(game->renderer);
        game->renderer = NULL;
    }
    if (game->window != NULL) {
        SDL_DestroyWindow(game->window);
        game->window = NULL;
    }
    if (game->audio_ok) {
        Mix_CloseAudio();
    }
    Mix_Quit();
    TTF_Quit();
    IMG_Quit();
    paths_shutdown();
    SDL_Quit();
    SDL_Log("Jogo encerrado.");
}

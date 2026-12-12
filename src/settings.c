#include "settings.h"

#include <SDL.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "paths.h"

void settings_set_defaults(Settings *s)
{
    s->window_width  = 1280;
    s->window_height = 720;
    s->fullscreen    = false;
    s->vsync         = true;
    s->music_volume  = 96;
    s->sfx_volume    = 110;
    s->show_debug    = false;
}

/* Remove espacos no inicio e no fim (modifica a string). */
static char *trim(char *str)
{
    while (isspace((unsigned char)*str)) {
        str++;
    }
    if (*str == '\0') {
        return str;
    }
    char *end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) {
        *end-- = '\0';
    }
    return str;
}

static bool parse_bool(const char *value)
{
    return SDL_strcasecmp(value, "1") == 0 ||
           SDL_strcasecmp(value, "true") == 0 ||
           SDL_strcasecmp(value, "sim") == 0 ||
           SDL_strcasecmp(value, "yes") == 0;
}

static int parse_int_clamped(const char *value, int min, int max, int fallback)
{
    char *end = NULL;
    long v = strtol(value, &end, 10);
    if (end == value) {
        return fallback;
    }
    if (v < min) v = min;
    if (v > max) v = max;
    return (int)v;
}

bool settings_load(Settings *s, const char *path)
{
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }

    char line[256];
    int line_number = 0;

    while (fgets(line, sizeof line, file) != NULL) {
        line_number++;
        char *text = trim(line);

        /* Linhas vazias, comentarios e cabecalhos [secao] sao ignorados */
        if (*text == '\0' || *text == '#' || *text == ';' || *text == '[') {
            continue;
        }

        char *equals = strchr(text, '=');
        if (equals == NULL) {
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                        "settings.ini:%d linha invalida ignorada", line_number);
            continue;
        }

        *equals = '\0';
        char *key   = trim(text);
        char *value = trim(equals + 1);

        if (strcmp(key, "window_width") == 0) {
            s->window_width = parse_int_clamped(value, 320, 7680, s->window_width);
        } else if (strcmp(key, "window_height") == 0) {
            s->window_height = parse_int_clamped(value, 180, 4320, s->window_height);
        } else if (strcmp(key, "fullscreen") == 0) {
            s->fullscreen = parse_bool(value);
        } else if (strcmp(key, "vsync") == 0) {
            s->vsync = parse_bool(value);
        } else if (strcmp(key, "music_volume") == 0) {
            s->music_volume = parse_int_clamped(value, 0, 128, s->music_volume);
        } else if (strcmp(key, "sfx_volume") == 0) {
            s->sfx_volume = parse_int_clamped(value, 0, 128, s->sfx_volume);
        } else if (strcmp(key, "show_debug") == 0) {
            s->show_debug = parse_bool(value);
        } else {
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                        "settings.ini:%d chave desconhecida '%s'", line_number, key);
        }
    }

    fclose(file);
    SDL_Log("Configuracoes carregadas de %s", path);
    return true;
}

void settings_load_all(Settings *s)
{
    char path[512];
    settings_set_defaults(s);
    if (paths_build(path, sizeof path, "config/settings.ini") && !settings_load(s, path)) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                    "config/settings.ini nao encontrado (usando padroes)");
    }
    if (paths_build(path, sizeof path, "saves/settings.ini")) {
        settings_load(s, path);
    }
}

bool settings_save_user(const Settings *s)
{
    char path[512];
    paths_ensure_dir("saves");
    if (!paths_build(path, sizeof path, "saves/settings.ini")) {
        return false;
    }
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Nao foi possivel gravar %s", path);
        return false;
    }
    fprintf(file, "# Preferencias do jogador (gerado pelo menu Opcoes)\n");
    fprintf(file, "window_width=%d\n", s->window_width);
    fprintf(file, "window_height=%d\n", s->window_height);
    fprintf(file, "fullscreen=%s\n", s->fullscreen ? "true" : "false");
    fprintf(file, "vsync=%s\n", s->vsync ? "true" : "false");
    fprintf(file, "music_volume=%d\n", s->music_volume);
    fprintf(file, "sfx_volume=%d\n", s->sfx_volume);
    fprintf(file, "show_debug=%s\n", s->show_debug ? "true" : "false");
    fclose(file);
    return true;
}

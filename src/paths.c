#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "paths.h"

#include <SDL.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define MAKE_DIR(path) mkdir(path, 0755)
#endif

static char *s_base_path = NULL;

bool paths_init(void)
{
    s_base_path = SDL_GetBasePath();
    if (s_base_path == NULL) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                    "SDL_GetBasePath falhou (%s). Usando pasta atual.", SDL_GetError());
        s_base_path = SDL_strdup("./");
    }
    return s_base_path != NULL;
}

void paths_shutdown(void)
{
    SDL_free(s_base_path);
    s_base_path = NULL;
}

const char *paths_base(void)
{
    return s_base_path != NULL ? s_base_path : "./";
}

bool paths_build(char *out, size_t out_size, const char *relative)
{
    int written = snprintf(out, out_size, "%s%s", paths_base(), relative);
    return written >= 0 && (size_t)written < out_size;
}

bool paths_ensure_dir(const char *relative)
{
    char path[512];
    if (!paths_build(path, sizeof path, relative)) {
        return false;
    }
    MAKE_DIR(path); /* falha silenciosa se ja existir */
    return true;
}

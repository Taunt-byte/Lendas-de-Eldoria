#include "paths.h"

#include <SDL.h>
#include <stdio.h>
#include <string.h>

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

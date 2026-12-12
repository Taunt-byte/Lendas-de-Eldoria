#include "render.h"

#include <SDL_image.h>

#include "paths.h"

static SDL_Renderer *s_renderer = NULL;
static SDL_Texture  *s_textures[TEX_COUNT];
static SDL_Texture  *s_missing = NULL;

static const char *const s_texture_files[TEX_COUNT] = {
    "assets/sprites/tileset.png",
    "assets/sprites/hero.png",
    "assets/sprites/npcs.png",
    "assets/sprites/enemies.png",
    "assets/sprites/boss.png",
    "assets/sprites/items.png",
    "assets/sprites/effects.png",
    "assets/ui/icons.png",
    "assets/ui/title.png",
};

/* Textura xadrez magenta usada quando um PNG esta faltando:
   o jogo continua rodando e o erro fica evidente na tela. */
static SDL_Texture *create_missing_texture(void)
{
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, 16, 16, 32, SDL_PIXELFORMAT_RGBA32);
    if (surface == NULL) {
        return NULL;
    }
    Uint32 magenta = SDL_MapRGBA(surface->format, 255, 0, 255, 255);
    Uint32 black   = SDL_MapRGBA(surface->format, 0, 0, 0, 255);
    for (int y = 0; y < 16; y++) {
        Uint32 *row = (Uint32 *)((Uint8 *)surface->pixels + y * surface->pitch);
        for (int x = 0; x < 16; x++) {
            row[x] = ((x / 4 + y / 4) % 2) ? magenta : black;
        }
    }
    SDL_Texture *tex = SDL_CreateTextureFromSurface(s_renderer, surface);
    SDL_FreeSurface(surface);
    return tex;
}

bool render_init(SDL_Renderer *renderer)
{
    s_renderer = renderer;
    s_missing = create_missing_texture();

    int loaded = 0;
    for (int i = 0; i < TEX_COUNT; i++) {
        char path[512];
        s_textures[i] = NULL;
        if (!paths_build(path, sizeof path, s_texture_files[i])) {
            continue;
        }
        s_textures[i] = IMG_LoadTexture(renderer, path);
        if (s_textures[i] == NULL) {
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Textura nao carregada: %s (%s)",
                        s_texture_files[i], IMG_GetError());
            continue;
        }
        SDL_SetTextureBlendMode(s_textures[i], SDL_BLENDMODE_BLEND);
        loaded++;
    }
    SDL_Log("Texturas carregadas: %d/%d", loaded, TEX_COUNT);
    return true;
}

void render_shutdown(void)
{
    for (int i = 0; i < TEX_COUNT; i++) {
        if (s_textures[i] != NULL) {
            SDL_DestroyTexture(s_textures[i]);
            s_textures[i] = NULL;
        }
    }
    if (s_missing != NULL) {
        SDL_DestroyTexture(s_missing);
        s_missing = NULL;
    }
    s_renderer = NULL;
}

SDL_Renderer *render_renderer(void)
{
    return s_renderer;
}

SDL_Texture *render_texture(TextureId id)
{
    if ((int)id < 0 || id >= TEX_COUNT || s_textures[id] == NULL) {
        return s_missing;
    }
    return s_textures[id];
}

void render_fill(int x, int y, int w, int h, SDL_Color c)
{
    SDL_Rect r = { x, y, w, h };
    SDL_SetRenderDrawColor(s_renderer, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(s_renderer, &r);
}

void render_outline(int x, int y, int w, int h, SDL_Color c)
{
    SDL_Rect r = { x, y, w, h };
    SDL_SetRenderDrawColor(s_renderer, c.r, c.g, c.b, c.a);
    SDL_RenderDrawRect(s_renderer, &r);
}

void render_sprite(TextureId id, int sx, int sy, int sw, int sh,
                   int dx, int dy, SDL_RendererFlip flip)
{
    render_sprite_ex(id, sx, sy, sw, sh, dx, dy, sw, sh, 0.0, flip, COLOR_WHITE_MOD);
}

void render_sprite_ex(TextureId id, int sx, int sy, int sw, int sh,
                      int dx, int dy, int dw, int dh,
                      double angle, SDL_RendererFlip flip, SDL_Color mod)
{
    SDL_Texture *tex = render_texture(id);
    if (tex == NULL) {
        return;
    }
    SDL_Rect src = { sx, sy, sw, sh };
    SDL_Rect dst = { dx, dy, dw, dh };
    SDL_SetTextureColorMod(tex, mod.r, mod.g, mod.b);
    SDL_SetTextureAlphaMod(tex, mod.a);
    if (angle == 0.0 && flip == SDL_FLIP_NONE) {
        SDL_RenderCopy(s_renderer, tex, &src, &dst);
    } else {
        SDL_RenderCopyEx(s_renderer, tex, &src, &dst, angle, NULL, flip);
    }
    SDL_SetTextureColorMod(tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(tex, 255);
}

void render_tile(int tile, int dx, int dy)
{
    render_sprite(TEX_TILESET, (tile % 16) * TILE_SIZE, (tile / 16) * TILE_SIZE,
                  TILE_SIZE, TILE_SIZE, dx, dy, SDL_FLIP_NONE);
}

void render_item_icon(int icon, int dx, int dy)
{
    if (icon < 0) return;
    render_sprite(TEX_ITEMS, (icon % 16) * 16, (icon / 16) * 16, 16, 16, dx, dy, SDL_FLIP_NONE);
}

void render_ui_icon(UiIcon icon, int dx, int dy)
{
    render_sprite(TEX_ICONS, (int)icon * 8, 0, 8, 8, dx, dy, SDL_FLIP_NONE);
}

void render_panel(int x, int y, int w, int h)
{
    render_fill(x, y, w, h, (SDL_Color){ 22, 20, 44, 236 });
    render_outline(x, y, w, h, (SDL_Color){ 10, 8, 18, 255 });
    render_outline(x + 1, y + 1, w - 2, h - 2, (SDL_Color){ 196, 160, 92, 255 });
    render_outline(x + 2, y + 2, w - 4, h - 4, (SDL_Color){ 70, 58, 110, 255 });
}

void render_panel_highlight(int x, int y, int w, int h)
{
    render_fill(x, y, w, h, (SDL_Color){ 90, 76, 150, 160 });
    render_outline(x, y, w, h, (SDL_Color){ 240, 210, 120, 255 });
}

void render_bar(int x, int y, int w, int h, int value, int max, SDL_Color fill)
{
    render_fill(x, y, w, h, (SDL_Color){ 10, 8, 18, 255 });
    render_fill(x + 1, y + 1, w - 2, h - 2, (SDL_Color){ 50, 40, 60, 255 });
    if (max > 0 && value > 0) {
        int inner = (w - 2) * clampi(value, 0, max) / max;
        render_fill(x + 1, y + 1, inner, h - 2, fill);
        SDL_Color light = { (Uint8)SDL_min(255, fill.r + 50), (Uint8)SDL_min(255, fill.g + 50),
                            (Uint8)SDL_min(255, fill.b + 50), 255 };
        render_fill(x + 1, y + 1, inner, 1, light);
    }
}

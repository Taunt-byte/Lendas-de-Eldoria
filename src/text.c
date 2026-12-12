#include "text.h"

#include <SDL_ttf.h>
#include <string.h>

#include "paths.h"
#include "render.h"

#define TEXT_CACHE_SIZE   192
#define WRAP_MAX_LINES    24
#define WRAP_LINE_BYTES   256

typedef struct FontSpec {
    const char *file;
    int base_size;      /* em pixels da resolucao interna */
} FontSpec;

static const FontSpec s_specs[FONT_COUNT] = {
    { "assets/fonts/DejaVuSans.ttf",        7 },
    { "assets/fonts/DejaVuSans.ttf",        8 },
    { "assets/fonts/DejaVuSans-Bold.ttf",   8 },
    { "assets/fonts/DejaVuSerif-Bold.ttf", 24 },
};

typedef struct CacheEntry {
    bool         used;
    FontId       font;
    Uint32       color;
    Uint32       hash;
    char        *str;
    SDL_Texture *texture;
    int          w, h;       /* em pixels reais */
    Uint32       stamp;
} CacheEntry;

static TTF_Font   *s_fonts[FONT_COUNT];
static int         s_scale = 0;
static Uint32      s_frame = 0;
static CacheEntry  s_cache[TEXT_CACHE_SIZE];

/* ------------------------------------------------------------------ */

static Uint32 hash_string(const char *s)
{
    Uint32 h = 2166136261u;   /* FNV-1a */
    while (*s) {
        h ^= (Uint8)*s++;
        h *= 16777619u;
    }
    return h;
}

static Uint32 pack_color(SDL_Color c)
{
    return ((Uint32)c.r << 24) | ((Uint32)c.g << 16) | ((Uint32)c.b << 8) | c.a;
}

static void cache_clear(void)
{
    for (int i = 0; i < TEXT_CACHE_SIZE; i++) {
        if (s_cache[i].used) {
            SDL_DestroyTexture(s_cache[i].texture);
            SDL_free(s_cache[i].str);
        }
        s_cache[i].used = false;
    }
}

static void close_fonts(void)
{
    for (int i = 0; i < FONT_COUNT; i++) {
        if (s_fonts[i] != NULL) {
            TTF_CloseFont(s_fonts[i]);
            s_fonts[i] = NULL;
        }
    }
}

static void open_fonts(int scale)
{
    close_fonts();
    cache_clear();
    for (int i = 0; i < FONT_COUNT; i++) {
        char path[512];
        if (!paths_build(path, sizeof path, s_specs[i].file)) {
            continue;
        }
        s_fonts[i] = TTF_OpenFont(path, s_specs[i].base_size * scale);
        if (s_fonts[i] == NULL) {
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Fonte nao carregada: %s (%s)",
                        s_specs[i].file, TTF_GetError());
        } else {
            TTF_SetFontHinting(s_fonts[i], TTF_HINTING_LIGHT);
        }
    }
    s_scale = scale;
}

static int current_scale(void)
{
    float sx = 1.0f, sy = 1.0f;
    SDL_RenderGetScale(render_renderer(), &sx, &sy);
    int scale = (int)(SDL_min(sx, sy) + 0.01f);
    return scale < 1 ? 1 : scale;
}

bool text_init(void)
{
    SDL_memset(s_cache, 0, sizeof s_cache);
    SDL_memset(s_fonts, 0, sizeof s_fonts);
    open_fonts(current_scale());
    return s_fonts[FONT_NORMAL] != NULL;
}

void text_shutdown(void)
{
    cache_clear();
    close_fonts();
}

void text_begin_frame(void)
{
    s_frame++;
    int scale = current_scale();
    if (scale != s_scale) {
        open_fonts(scale);
    }
}

/* Busca no cache ou rasteriza a string. */
static CacheEntry *get_entry(FontId font, const char *str, SDL_Color color)
{
    if ((int)font < 0 || font >= FONT_COUNT || s_fonts[font] == NULL || str == NULL || str[0] == '\0') {
        return NULL;
    }

    Uint32 hash = hash_string(str);
    color.a = 255;                    /* alpha e aplicado na hora de desenhar */
    Uint32 packed = pack_color(color);
    int victim = 0;
    Uint32 oldest = 0xFFFFFFFFu;

    for (int i = 0; i < TEXT_CACHE_SIZE; i++) {
        CacheEntry *e = &s_cache[i];
        if (!e->used) {
            if (oldest != 0) {
                victim = i;
                oldest = 0;
            }
            continue;
        }
        if (e->hash == hash && e->font == font && e->color == packed && strcmp(e->str, str) == 0) {
            e->stamp = s_frame;
            return e;
        }
        if (e->stamp < oldest) {
            oldest = e->stamp;
            victim = i;
        }
    }

    SDL_Surface *surface = TTF_RenderUTF8_Blended(s_fonts[font], str, color);
    if (surface == NULL) {
        return NULL;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(render_renderer(), surface);
    int w = surface->w, h = surface->h;
    SDL_FreeSurface(surface);
    if (texture == NULL) {
        return NULL;
    }

    CacheEntry *e = &s_cache[victim];
    if (e->used) {
        SDL_DestroyTexture(e->texture);
        SDL_free(e->str);
    }
    e->used = true;
    e->font = font;
    e->color = packed;
    e->hash = hash;
    e->str = SDL_strdup(str);
    e->texture = texture;
    e->w = w;
    e->h = h;
    e->stamp = s_frame;
    return e;
}

int text_width(FontId font, const char *str)
{
    if ((int)font < 0 || font >= FONT_COUNT || s_fonts[font] == NULL || str == NULL) {
        return 0;
    }
    int w = 0, h = 0;
    TTF_SizeUTF8(s_fonts[font], str, &w, &h);
    return (w + s_scale - 1) / s_scale;
}

int text_line_height(FontId font)
{
    if ((int)font < 0 || font >= FONT_COUNT || s_fonts[font] == NULL) {
        return 8;
    }
    return (TTF_FontLineSkip(s_fonts[font]) + s_scale - 1) / s_scale;
}

void text_draw(FontId font, const char *str, int x, int y, SDL_Color color, TextAlign align)
{
    CacheEntry *e = get_entry(font, str, color);
    if (e == NULL) {
        return;
    }
    float w = (float)e->w / (float)s_scale;
    float h = (float)e->h / (float)s_scale;
    float dx = (float)x;
    if (align == ALIGN_CENTER) {
        dx -= w / 2.0f;
    } else if (align == ALIGN_RIGHT) {
        dx -= w;
    }
    /* Alinha ao pixel fisico para nao borrar */
    dx = (float)((int)(dx * s_scale)) / (float)s_scale;
    SDL_FRect dst = { dx, (float)y, w, h };
    SDL_SetTextureAlphaMod(e->texture, color.a);
    SDL_RenderCopyF(render_renderer(), e->texture, NULL, &dst);
    SDL_SetTextureAlphaMod(e->texture, 255);
}

void text_draw_shadow(FontId font, const char *str, int x, int y, SDL_Color color, TextAlign align)
{
    SDL_Color shadow = { 10, 8, 16, color.a };
    text_draw(font, str, x + 1, y + 1, shadow, align);
    text_draw(font, str, x, y, color, align);
}

int text_char_count(const char *str)
{
    int count = 0;
    for (const unsigned char *p = (const unsigned char *)str; *p; p++) {
        if ((*p & 0xC0) != 0x80) {
            count++;
        }
    }
    return count;
}

/* Copia no maximo 'chars' codepoints de src para dst. */
static void copy_chars(char *dst, size_t dst_size, const char *src, int chars)
{
    size_t i = 0;
    int count = 0;
    while (src[i] != '\0' && i + 1 < dst_size) {
        if (((unsigned char)src[i] & 0xC0) != 0x80) {
            if (count == chars) {
                break;
            }
            count++;
        }
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

/* Quebra o texto em linhas que cabem em max_width. */
static int wrap_lines(FontId font, const char *str, int max_width,
                      char lines[WRAP_MAX_LINES][WRAP_LINE_BYTES])
{
    int count = 0;
    char current[WRAP_LINE_BYTES] = "";
    const char *p = str;

    while (*p != '\0' && count < WRAP_MAX_LINES) {
        /* extrai a proxima palavra */
        char word[WRAP_LINE_BYTES];
        size_t len = 0;
        while (p[len] != '\0' && p[len] != ' ' && p[len] != '\n' && len + 1 < sizeof word) {
            len++;
        }
        memcpy(word, p, len);
        word[len] = '\0';
        p += len;

        char candidate[WRAP_LINE_BYTES];
        if (current[0] != '\0') {
            SDL_snprintf(candidate, sizeof candidate, "%s %s", current, word);
        } else {
            SDL_snprintf(candidate, sizeof candidate, "%s", word);
        }

        if (current[0] != '\0' && text_width(font, candidate) > max_width) {
            SDL_strlcpy(lines[count++], current, WRAP_LINE_BYTES);
            SDL_strlcpy(current, word, sizeof current);
        } else {
            SDL_strlcpy(current, candidate, sizeof current);
        }

        if (*p == '\n') {
            if (count < WRAP_MAX_LINES) {
                SDL_strlcpy(lines[count++], current, WRAP_LINE_BYTES);
            }
            current[0] = '\0';
            p++;
        } else if (*p == ' ') {
            p++;
        }
    }
    if (current[0] != '\0' && count < WRAP_MAX_LINES) {
        SDL_strlcpy(lines[count++], current, WRAP_LINE_BYTES);
    }
    return count;
}

int text_draw_wrapped(FontId font, const char *str, int x, int y, int max_width,
                      SDL_Color color, int max_chars)
{
    static char lines[WRAP_MAX_LINES][WRAP_LINE_BYTES];
    int count = wrap_lines(font, str, max_width, lines);
    int line_h = text_line_height(font);
    int budget = max_chars;

    for (int i = 0; i < count; i++) {
        if (max_chars >= 0) {
            if (budget <= 0) {
                break;
            }
            int n = text_char_count(lines[i]);
            if (n > budget) {
                char partial[WRAP_LINE_BYTES];
                copy_chars(partial, sizeof partial, lines[i], budget);
                text_draw(font, partial, x, y + i * line_h, color, ALIGN_LEFT);
                break;
            }
            budget -= n + 1; /* +1 pelo espaco/quebra consumido */
        }
        text_draw(font, lines[i], x, y + i * line_h, color, ALIGN_LEFT);
    }
    return count * line_h;
}

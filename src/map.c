#include "map.h"

#include <stdio.h>
#include <string.h>

#include "paths.h"
#include "render.h"

/* ------------------------------------------------------------------ */
/* Legenda: caractere do arquivo -> tile                               */
/* ------------------------------------------------------------------ */

typedef struct TileLegend {
    char  symbol;
    Uint8 tile;
    bool  solid;
} TileLegend;

static const TileLegend s_ground_legend[] = {
    { '.', 0,  false }, { ',', 1,  false }, { '"', 2,  false }, { ':', 3,  false },
    { '~', 4,  true  }, { 's', 6,  false }, { '=', 7,  false }, { '_', 8,  false },
    { 'c', 9,  false }, { 'f', 10, false }, { 'w', 11, false }, { 'p', 12, false },
    { 'd', 13, false }, { 'l', 14, true  }, { ' ', 15, true  }, { 'h', 45, false },
};

static const TileLegend s_object_legend[] = {
    { 'T', 16, true  }, { 't', 17, true  }, { 'b', 18, true  }, { 'r', 19, true  },
    { 'W', 20, true  }, { 'C', 21, true  }, { 'H', 22, true  }, { 'R', 23, true  },
    { 'D', 24, false }, { 'F', 25, true  }, { 'S', 26, true  }, { 'L', 27, true  },
    { 'X', 29, true  }, { 'P', 30, true  }, { 'B', 31, true  }, { 'O', 32, true  },
    { 'm', 33, false }, { 'G', 34, true  }, { 'Y', 35, true  }, { 'U', 38, true  },
    { 'K', 39, true  }, { '>', 40, false }, { 'x', 41, false }, { 'k', 42, false },
    { 'w', 43, false },
};

/* Tabela de solidez por indice de tile (preenchida a partir das legendas) */
static bool s_solid[256];
static bool s_solid_ready = false;

static void build_solid_table(void)
{
    if (s_solid_ready) return;
    SDL_memset(s_solid, 0, sizeof s_solid);
    for (int i = 0; i < ARRAY_LEN(s_ground_legend); i++) {
        s_solid[s_ground_legend[i].tile] = s_ground_legend[i].solid;
    }
    for (int i = 0; i < ARRAY_LEN(s_object_legend); i++) {
        s_solid[s_object_legend[i].tile] = s_object_legend[i].solid;
    }
    s_solid[TILE_WATER_B] = true;
    s_solid[TILE_TORCH_B] = true;
    s_solid_ready = true;
}

static Uint8 lookup(const TileLegend *legend, int count, char symbol, Uint8 fallback)
{
    for (int i = 0; i < count; i++) {
        if (legend[i].symbol == symbol) {
            return legend[i].tile;
        }
    }
    return fallback;
}

/* ------------------------------------------------------------------ */
/* Identificacao dos mapas                                             */
/* ------------------------------------------------------------------ */

static const char *const s_map_keys[MAP_COUNT] = { "vila", "floresta", "caverna", "castelo" };

const char *map_key(MapId id)
{
    return ((int)id >= 0 && id < MAP_COUNT) ? s_map_keys[id] : "?";
}

MapId map_id_from_key(const char *key)
{
    for (int i = 0; i < MAP_COUNT; i++) {
        if (strcmp(key, s_map_keys[i]) == 0) {
            return (MapId)i;
        }
    }
    return MAP_COUNT;
}

/* ------------------------------------------------------------------ */
/* Leitura do arquivo                                                  */
/* ------------------------------------------------------------------ */

typedef enum Section { SECTION_HEADER, SECTION_GROUND, SECTION_OBJECTS, SECTION_ENTITIES } Section;

static char *read_file(const char *path)
{
    SDL_RWops *rw = SDL_RWFromFile(path, "rb");
    if (rw == NULL) {
        return NULL;
    }
    Sint64 size = SDL_RWsize(rw);
    if (size <= 0) {
        SDL_RWclose(rw);
        return NULL;
    }
    char *data = SDL_malloc((size_t)size + 1);
    if (data == NULL) {
        SDL_RWclose(rw);
        return NULL;
    }
    size_t read = SDL_RWread(rw, data, 1, (size_t)size);
    SDL_RWclose(rw);
    data[read] = '\0';
    return data;
}

static void parse_header(Map *map, const char *line)
{
    if (strncmp(line, "name=", 5) == 0) {
        SDL_strlcpy(map->name, line + 5, sizeof map->name);
    } else if (strncmp(line, "size=", 5) == 0) {
        sscanf(line + 5, "%d %d", &map->width, &map->height);
        map->width = clampi(map->width, 1, MAP_MAX_W);
        map->height = clampi(map->height, 1, MAP_MAX_H);
    } else if (strncmp(line, "music=", 6) == 0) {
        map->music = audio_music_from_key(line + 6);
    } else if (strncmp(line, "ambient=", 8) == 0) {
        map->ambient = clampi(SDL_atoi(line + 8), 0, 255);
    } else if (strncmp(line, "start=", 6) == 0) {
        sscanf(line + 6, "%d %d", &map->start_x, &map->start_y);
    }
}

static void parse_entity(Map *map, const char *line, int line_number)
{
    char kind[16] = "";
    int consumed = 0;
    if (sscanf(line, "%15s%n", kind, &consumed) != 1) {
        return;
    }
    const char *rest = line + consumed;

    if (strcmp(kind, "warp") == 0) {
        if (map->warp_count >= MAP_MAX_WARPS) return;
        Warp *w = &map->warps[map->warp_count];
        char target[MAP_KEY_LEN] = "", facing[16] = "down";
        w->required_quest[0] = '\0';
        int n = sscanf(rest, "%d %d %d %d %23s %d %d %15s %23s", &w->x, &w->y, &w->w, &w->h,
                       target, &w->target_x, &w->target_y, facing, w->required_quest);
        if (n < 7 || map_id_from_key(target) == MAP_COUNT) {
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s.map:%d warp invalido",
                        map_key(map->id), line_number);
            return;
        }
        if (n < 9) w->required_quest[0] = '\0';
        w->target = map_id_from_key(target);
        w->facing = dir_from_name(facing);
        map->warp_count++;
        return;
    }

    if (map->spawn_count >= MAP_MAX_SPAWNS) return;
    MapSpawn *s = &map->spawns[map->spawn_count];
    SDL_memset(s, 0, sizeof *s);

    if (strcmp(kind, "npc") == 0 || strcmp(kind, "enemy") == 0) {
        s->kind = kind[0] == 'n' ? SPAWN_NPC : SPAWN_ENEMY;
        if (sscanf(rest, "%23s %d %d", s->key, &s->x, &s->y) != 3) goto invalid;
    } else if (strcmp(kind, "chest") == 0) {
        s->kind = SPAWN_CHEST;
        if (sscanf(rest, "%d %d %23s %d %d", &s->x, &s->y, s->key, &s->quantity, &s->flag) != 5) goto invalid;
    } else if (strcmp(kind, "sign") == 0) {
        s->kind = SPAWN_SIGN;
        int text_start = 0;
        if (sscanf(rest, "%d %d %n", &s->x, &s->y, &text_start) < 2) goto invalid;
        SDL_strlcpy(s->text, rest + text_start, sizeof s->text);
    } else {
        goto invalid;
    }
    map->spawn_count++;
    return;

invalid:
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s.map:%d entidade invalida: %s",
                map_key(map->id), line_number, line);
}

bool map_load(Map *map, MapId id)
{
    build_solid_table();
    SDL_memset(map, 0, sizeof *map);
    map->id = id;
    map->music = MUSIC_NONE;
    SDL_strlcpy(map->name, map_key(id), sizeof map->name);
    SDL_memset(map->objects, TILE_EMPTY, sizeof map->objects);

    char rel[128], path[512];
    SDL_snprintf(rel, sizeof rel, "assets/maps/%s.map", map_key(id));
    if (!paths_build(path, sizeof path, rel)) {
        return false;
    }
    char *data = read_file(path);
    if (data == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Mapa nao encontrado: %s", rel);
        return false;
    }

    Section section = SECTION_HEADER;
    int row = 0, line_number = 0;
    bool warned = false;
    char *cursor = data;

    while (*cursor != '\0') {
        char *line = cursor;
        char *end = strchr(cursor, '\n');
        if (end != NULL) {
            *end = '\0';
            cursor = end + 1;
        } else {
            cursor += strlen(cursor);
        }
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\r') {
            line[--len] = '\0';
        }
        line_number++;

        if (line[0] == '[') {
            if (strcmp(line, "[ground]") == 0) section = SECTION_GROUND;
            else if (strcmp(line, "[objects]") == 0) section = SECTION_OBJECTS;
            else if (strcmp(line, "[entities]") == 0) section = SECTION_ENTITIES;
            row = 0;
            continue;
        }

        switch (section) {
        case SECTION_HEADER:
            if (line[0] != '#' && len > 0) parse_header(map, line);
            break;

        case SECTION_GROUND:
        case SECTION_OBJECTS:
            if (row < map->height) {
                for (int x = 0; x < map->width; x++) {
                    char c = x < (int)len ? line[x] : '.';
                    if (section == SECTION_GROUND) {
                        Uint8 t = lookup(s_ground_legend, ARRAY_LEN(s_ground_legend), c, 255);
                        if (t == 255) {
                            if (!warned) {
                                SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                                            "%s: caractere de chao desconhecido '%c'", rel, c);
                                warned = true;
                            }
                            t = 0;
                        }
                        map->ground[row][x] = t;
                    } else {
                        map->objects[row][x] = (c == '.') ? TILE_EMPTY
                            : lookup(s_object_legend, ARRAY_LEN(s_object_legend), c, TILE_EMPTY);
                    }
                }
                row++;
            }
            break;

        case SECTION_ENTITIES:
            if (line[0] != '#' && len > 0) parse_entity(map, line, line_number);
            break;
        }
    }

    SDL_free(data);
    SDL_Log("Mapa '%s' carregado (%dx%d, %d warps, %d entidades)",
            map->name, map->width, map->height, map->warp_count, map->spawn_count);
    return true;
}

/* ------------------------------------------------------------------ */
/* Consultas                                                           */
/* ------------------------------------------------------------------ */

int map_pixel_width(const Map *map)
{
    return map->width * TILE_SIZE;
}

int map_pixel_height(const Map *map)
{
    return map->height * TILE_SIZE;
}

bool map_tile_solid(const Map *map, int tx, int ty)
{
    if (tx < 0 || ty < 0 || tx >= map->width || ty >= map->height) {
        return true;
    }
    if (s_solid[map->ground[ty][tx]]) {
        return true;
    }
    Uint8 obj = map->objects[ty][tx];
    return obj != TILE_EMPTY && s_solid[obj];
}

bool map_area_solid(const Map *map, float x, float y, float w, float h)
{
    int x0 = (int)SDL_floorf(x / TILE_SIZE);
    int y0 = (int)SDL_floorf(y / TILE_SIZE);
    int x1 = (int)SDL_floorf((x + w - 0.01f) / TILE_SIZE);
    int y1 = (int)SDL_floorf((y + h - 0.01f) / TILE_SIZE);
    for (int ty = y0; ty <= y1; ty++) {
        for (int tx = x0; tx <= x1; tx++) {
            if (map_tile_solid(map, tx, ty)) {
                return true;
            }
        }
    }
    return false;
}

const Warp *map_warp_at(const Map *map, float x, float y, float w, float h)
{
    for (int i = 0; i < map->warp_count; i++) {
        const Warp *wp = &map->warps[i];
        if (rects_overlap(x, y, w, h,
                          (float)(wp->x * TILE_SIZE), (float)(wp->y * TILE_SIZE),
                          (float)(wp->w * TILE_SIZE), (float)(wp->h * TILE_SIZE))) {
            return wp;
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------ */
/* Renderizacao                                                        */
/* ------------------------------------------------------------------ */

void map_render(const Map *map, int cam_x, int cam_y, float time)
{
    int x0 = clampi(cam_x / TILE_SIZE, 0, map->width - 1);
    int y0 = clampi(cam_y / TILE_SIZE, 0, map->height - 1);
    int x1 = clampi((cam_x + VIRTUAL_WIDTH) / TILE_SIZE + 1, 0, map->width - 1);
    int y1 = clampi((cam_y + VIRTUAL_HEIGHT) / TILE_SIZE + 1, 0, map->height - 1);
    bool phase = ((int)(time * 2.0f)) % 2 == 1;   /* alterna 2x por segundo */

    for (int ty = y0; ty <= y1; ty++) {
        for (int tx = x0; tx <= x1; tx++) {
            int sx = tx * TILE_SIZE - cam_x;
            int sy = ty * TILE_SIZE - cam_y;

            int g = map->ground[ty][tx];
            if (g == TILE_WATER_A && phase) g = TILE_WATER_B;
            render_tile(g, sx, sy);

            int o = map->objects[ty][tx];
            if (o != TILE_EMPTY) {
                if (o == TILE_TORCH_A && ((int)(time * 6.0f + tx) % 2)) o = TILE_TORCH_B;
                render_tile(o, sx, sy);
            }
        }
    }
}

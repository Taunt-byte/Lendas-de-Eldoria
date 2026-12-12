#ifndef ELDORIA_MAP_H
#define ELDORIA_MAP_H

#include "audio.h"
#include "common.h"

/*
 * Modulo Map
 * Carrega mapas de assets/maps/<nome>.map (texto, um caractere por tile),
 * responde perguntas de colisao e desenha apenas os tiles visiveis.
 * Entidades sao guardadas como CHAVES de texto ("slime", "anciao") e
 * resolvidas pelo World, entao este modulo nao depende de NPC/Enemy.
 */

#define MAP_MAX_W       96
#define MAP_MAX_H       96
#define MAP_MAX_WARPS   16
#define MAP_MAX_SPAWNS  96
#define MAP_KEY_LEN     24
#define MAP_TEXT_LEN    160
#define MAP_NAME_LEN    48

#define TILE_EMPTY      255

/* Indices no tileset.png usados diretamente pelo codigo */
enum {
    TILE_WATER_A     = 4,
    TILE_WATER_B     = 5,
    TILE_TORCH_A     = 27,
    TILE_TORCH_B     = 28,
    TILE_CHEST_CLOSED = 36,
    TILE_CHEST_OPEN  = 37,
    TILE_BARRIER     = 44
};

typedef enum MapId {
    MAP_VILLAGE = 0,
    MAP_FOREST,
    MAP_CAVE,
    MAP_CASTLE,
    MAP_COUNT
} MapId;

typedef struct Warp {
    int       x, y, w, h;               /* area em tiles */
    MapId     target;
    int       target_x, target_y;       /* tile de chegada */
    Direction facing;
    char      required_quest[MAP_KEY_LEN];  /* "" = livre */
} Warp;

typedef enum SpawnKind {
    SPAWN_NPC = 0,
    SPAWN_ENEMY,
    SPAWN_CHEST,
    SPAWN_SIGN
} SpawnKind;

typedef struct MapSpawn {
    SpawnKind kind;
    char      key[MAP_KEY_LEN];   /* npc/inimigo/item */
    int       x, y;               /* tile */
    int       quantity;           /* baus */
    int       flag;               /* baus: flag de "ja aberto" */
    char      text[MAP_TEXT_LEN]; /* placas */
} MapSpawn;

typedef struct Map {
    MapId    id;
    char     name[MAP_NAME_LEN];
    int      width, height;       /* em tiles */
    MusicId  music;
    int      ambient;             /* 0..255: escuridao */
    int      start_x, start_y;
    Uint8    ground[MAP_MAX_H][MAP_MAX_W];
    Uint8    objects[MAP_MAX_H][MAP_MAX_W];
    Warp     warps[MAP_MAX_WARPS];
    int      warp_count;
    MapSpawn spawns[MAP_MAX_SPAWNS];
    int      spawn_count;
} Map;

bool map_load(Map *map, MapId id);

const char *map_key(MapId id);
MapId map_id_from_key(const char *key);   /* MAP_COUNT se invalido */

int map_pixel_width(const Map *map);
int map_pixel_height(const Map *map);

/* Fora dos limites conta como solido. */
bool map_tile_solid(const Map *map, int tx, int ty);
bool map_area_solid(const Map *map, float x, float y, float w, float h);

/* Primeiro warp cuja area toca o retangulo (em pixels), ou NULL. */
const Warp *map_warp_at(const Map *map, float x, float y, float w, float h);

/* Desenha chao + objetos visiveis. time anima agua e tochas. */
void map_render(const Map *map, int cam_x, int cam_y, float time);

#endif /* ELDORIA_MAP_H */

#ifndef ELDORIA_AUDIO_H
#define ELDORIA_AUDIO_H

#include <stdbool.h>

/*
 * Modulo Audio
 * Musica de fundo (uma por regiao) e efeitos sonoros via SDL_mixer.
 * Se nao houver dispositivo de som, todas as funcoes viram no-op.
 */

typedef enum SoundId {
    SFX_SWING = 0,
    SFX_HIT,
    SFX_HURT,
    SFX_ENEMY_DIE,
    SFX_PICKUP,
    SFX_COIN,
    SFX_LEVELUP,
    SFX_MENU_MOVE,
    SFX_MENU_SELECT,
    SFX_MENU_BACK,
    SFX_DOOR,
    SFX_TALK,
    SFX_POTION,
    SFX_QUEST,
    SFX_FIREBALL,
    SFX_CHEST,
    SFX_BOSS_ROAR,
    SFX_ERROR,
    SFX_MAGIC_HIT,
    SFX_COUNT
} SoundId;

typedef enum MusicId {
    MUSIC_NONE = -1,
    MUSIC_TITLE = 0,
    MUSIC_VILLAGE,
    MUSIC_FOREST,
    MUSIC_CAVE,
    MUSIC_CASTLE,
    MUSIC_BOSS,
    MUSIC_VICTORY,
    MUSIC_COUNT
} MusicId;

bool audio_init(int music_volume, int sfx_volume);
void audio_shutdown(void);
bool audio_available(void);

void audio_play_sfx(SoundId id);

/* Nao reinicia se a mesma musica ja estiver tocando. */
void audio_play_music(MusicId id, bool loop);
void audio_stop_music(void);
MusicId audio_current_music(void);

void audio_set_volumes(int music_volume, int sfx_volume);

/* "vila" -> MUSIC_VILLAGE (usado pelos arquivos de mapa) */
MusicId audio_music_from_key(const char *key);

#endif /* ELDORIA_AUDIO_H */

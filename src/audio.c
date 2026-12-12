#include "audio.h"

#include <SDL.h>
#include <SDL_mixer.h>
#include <string.h>

#include "paths.h"

static const char *const s_sound_files[SFX_COUNT] = {
    "swing", "hit", "hurt", "enemy_die", "pickup", "coin", "levelup",
    "menu_move", "menu_select", "menu_back", "door", "talk", "potion",
    "quest", "fireball", "chest", "boss_roar", "error", "magic_hit"
};

static const char *const s_music_keys[MUSIC_COUNT] = {
    "titulo", "vila", "floresta", "caverna", "castelo", "chefe", "vitoria"
};

static bool       s_available = false;
static Mix_Chunk *s_sounds[SFX_COUNT];
static Mix_Music *s_music[MUSIC_COUNT];
static Uint32     s_last_played[SFX_COUNT];
static MusicId    s_current = MUSIC_NONE;

bool audio_init(int music_volume, int sfx_volume)
{
    SDL_memset(s_sounds, 0, sizeof s_sounds);
    SDL_memset(s_music, 0, sizeof s_music);
    SDL_memset(s_last_played, 0, sizeof s_last_played);

    Mix_Init(MIX_INIT_OGG);
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) != 0) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                    "Audio indisponivel (%s). Seguindo sem som.", Mix_GetError());
        s_available = false;
        return false;
    }
    Mix_AllocateChannels(16);
    s_available = true;

    char path[512];
    for (int i = 0; i < SFX_COUNT; i++) {
        char rel[128];
        SDL_snprintf(rel, sizeof rel, "assets/sounds/%s.wav", s_sound_files[i]);
        if (paths_build(path, sizeof path, rel)) {
            s_sounds[i] = Mix_LoadWAV(path);
            if (s_sounds[i] == NULL) {
                SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Som nao carregado: %s", rel);
            }
        }
    }
    for (int i = 0; i < MUSIC_COUNT; i++) {
        char rel[128];
        SDL_snprintf(rel, sizeof rel, "assets/music/%s.wav", s_music_keys[i]);
        if (paths_build(path, sizeof path, rel)) {
            s_music[i] = Mix_LoadMUS(path);
            if (s_music[i] == NULL) {
                SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Musica nao carregada: %s", rel);
            }
        }
    }
    audio_set_volumes(music_volume, sfx_volume);
    return true;
}

void audio_shutdown(void)
{
    if (!s_available) {
        Mix_Quit();
        return;
    }
    Mix_HaltMusic();
    Mix_HaltChannel(-1);
    for (int i = 0; i < SFX_COUNT; i++) {
        if (s_sounds[i] != NULL) Mix_FreeChunk(s_sounds[i]);
        s_sounds[i] = NULL;
    }
    for (int i = 0; i < MUSIC_COUNT; i++) {
        if (s_music[i] != NULL) Mix_FreeMusic(s_music[i]);
        s_music[i] = NULL;
    }
    Mix_CloseAudio();
    Mix_Quit();
    s_available = false;
}

bool audio_available(void)
{
    return s_available;
}

void audio_play_sfx(SoundId id)
{
    if (!s_available || (int)id < 0 || id >= SFX_COUNT || s_sounds[id] == NULL) {
        return;
    }
    /* Evita empilhar o mesmo som varias vezes no mesmo instante */
    Uint32 now = SDL_GetTicks() + 1;   /* +1: 0 significa "nunca tocou" */
    if (s_last_played[id] != 0 && now - s_last_played[id] < 40) {
        return;
    }
    s_last_played[id] = now;
    Mix_PlayChannel(-1, s_sounds[id], 0);
}

void audio_play_music(MusicId id, bool loop)
{
    if (!s_available || id == s_current) {
        return;
    }
    s_current = id;
    if (id == MUSIC_NONE || (int)id < 0 || id >= MUSIC_COUNT || s_music[id] == NULL) {
        Mix_HaltMusic();
        return;
    }
    Mix_FadeInMusic(s_music[id], loop ? -1 : 1, 400);
}

void audio_stop_music(void)
{
    if (s_available) {
        Mix_FadeOutMusic(300);
    }
    s_current = MUSIC_NONE;
}

MusicId audio_current_music(void)
{
    return s_current;
}

void audio_set_volumes(int music_volume, int sfx_volume)
{
    if (!s_available) {
        return;
    }
    Mix_VolumeMusic(music_volume);
    Mix_Volume(-1, sfx_volume);
}

MusicId audio_music_from_key(const char *key)
{
    for (int i = 0; i < MUSIC_COUNT; i++) {
        if (strcmp(key, s_music_keys[i]) == 0) {
            return (MusicId)i;
        }
    }
    return MUSIC_NONE;
}

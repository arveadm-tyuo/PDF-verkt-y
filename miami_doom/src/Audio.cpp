#include "Audio.h"
#include "AssetManager.h"

#include <SDL2/SDL_mixer.h>
#include <iostream>

bool Audio::init(int frequency, int channels, int chunkSize) {
    if (Mix_OpenAudio(frequency, MIX_DEFAULT_FORMAT, channels, chunkSize) < 0) {
        std::cerr << "[Audio] Mix_OpenAudio failed: " << Mix_GetError() << "\n";
        return false;
    }
    Mix_AllocateChannels(16);
    m_initialised = true;
    return true;
}

void Audio::shutdown() {
    if (m_initialised) {
        Mix_HaltMusic();
        Mix_CloseAudio();
        m_initialised = false;
    }
}

void Audio::playMusic(const std::string& key, bool loop) {
    if (!m_initialised) return;
    Mix_Music* mus = AssetManager::instance().getMusic(key);
    if (!mus) return;
    Mix_VolumeMusic(static_cast<int>(musicVolume * MIX_MAX_VOLUME));
    Mix_PlayMusic(mus, loop ? -1 : 1);
}

void Audio::stopMusic() {
    if (m_initialised) Mix_FadeOutMusic(500);
}

void Audio::setMusicVolume(float v) {
    musicVolume = v;
    if (m_initialised) Mix_VolumeMusic(static_cast<int>(v * MIX_MAX_VOLUME));
}

void Audio::setSfxVolume(float v) {
    sfxVolume = v;
    if (m_initialised) Mix_Volume(-1, static_cast<int>(v * MIX_MAX_VOLUME));
}

void Audio::playSound(const char* key, float volume, int channel) {
    if (!m_initialised || !key) return;
    Mix_Chunk* chunk = AssetManager::instance().getSound(key);
    if (!chunk) return;
    Mix_VolumeChunk(chunk, static_cast<int>(volume * sfxVolume * MIX_MAX_VOLUME));
    Mix_PlayChannel(channel, chunk, 0);
}

void Audio::playSound(const std::string& key, float volume, int channel) {
    playSound(key.c_str(), volume, channel);
}

void Audio::preloadPlaceholders(AssetManager& assets) {
    struct SfxDef { const char* key; int freq; int durationMs; };
    static const SfxDef sfx[] = {
        {"pistol_fire",   800,  80},
        {"uzi_fire",      600,  50},
        {"shotgun_fire",  350, 120},
        {"punch",         300, 100},
        {"enemy_alert",   520,  90},
        {"enemy_hurt",    400,  80},
        {"enemy_attack",  550, 100},
        {"enemy_death",   250, 200},
        {"player_hurt",   380,  90},
        {"item_pickup",   880,  60},
        {"key_pickup",   1000,  80},
        {"door_open",     200, 300},
        {"empty_click",   200,  40},
        {"level_exit",    660, 400},
    };
    for (const auto& s : sfx) {
        // Only register placeholder if key not already loaded from file
        if (!assets.getSound(s.key)) {
            Mix_Chunk* chunk = assets.generateBeepSound(s.freq, s.durationMs);
            if (chunk) assets.registerSound(s.key, chunk);
        }
    }
}

void Audio::preloadFiles(AssetManager& assets) {
    struct FileDef { const char* key; const char* path; };
    static const FileDef files[] = {
        {"pistol_fire",  "assets/sounds/pistol_fire.wav"},
        {"uzi_fire",     "assets/sounds/uzi_fire.wav"},
        {"shotgun_fire", "assets/sounds/shotgun_fire.wav"},
        {"punch",        "assets/sounds/punch.wav"},
        {"enemy_alert",  "assets/sounds/enemy_alert.wav"},
        {"enemy_hurt",   "assets/sounds/enemy_pain.wav"},
        {"enemy_attack", "assets/sounds/enemy_attack.wav"},
        {"enemy_death",  "assets/sounds/enemy_death.wav"},
        {"player_hurt",  "assets/sounds/player_pain.wav"},
        {"item_pickup",  "assets/sounds/item_pickup.wav"},
        {"key_pickup",   "assets/sounds/item_pickup.wav"},
        {"door_open",    "assets/sounds/door_open.wav"},
        {"empty_click",  "assets/sounds/empty_click.wav"},
        {"level_exit",   "assets/sounds/level_exit.wav"},
    };
    for (const auto& f : files) {
        Mix_Chunk* chunk = Mix_LoadWAV(f.path);
        if (chunk) assets.registerSound(f.key, chunk);
    }

    // Music files
    struct MusDef { const char* key; const char* path; };
    static const MusDef music[] = {
        {"music_e1", "assets/sounds/e1track.ogg"},
        {"music_e2", "assets/sounds/e2track.ogg"},
        {"music_e3", "assets/sounds/e3track.ogg"},
    };
    for (const auto& m : music) {
        Mix_Music* mus = Mix_LoadMUS(m.path);
        if (mus) {
            // Register in AssetManager music map — use loadMusic path fallback
            assets.loadMusic(m.path);  // may fail, ok
        }
        (void)mus;
    }
}

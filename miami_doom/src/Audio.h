#pragma once
#include <string>

class AssetManager;
class Player;
class Enemy;

class Audio {
public:
    bool init(int frequency = 44100, int channels = 2, int chunkSize = 2048);
    void shutdown();

    void playMusic(const std::string& key, bool loop = true);
    void stopMusic();
    void setMusicVolume(float v);
    void setSfxVolume(float v);

    void playSound(const char* key, float volume = 1.0f, int channel = -1);
    void playSound(const std::string& key, float volume = 1.0f, int channel = -1);

    void preloadPlaceholders(AssetManager& assets);
    void preloadFiles(AssetManager& assets);

    float sfxVolume   = 0.8f;
    float musicVolume = 0.7f;

private:
    bool m_initialised = false;

    static constexpr int CH_PLAYER  = 0;
    static constexpr int CH_WEAPON  = 1;
    static constexpr int CH_ENEMY   = 2;
};

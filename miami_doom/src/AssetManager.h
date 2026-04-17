#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <cstdint>

#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>

#include "Utils.h"

class AssetManager {
public:
    static AssetManager& instance();

    // Initialise (must be called after SDL_Init and IMG_Init)
    void init(SDL_Renderer* renderer);

    // ---------- Textures ----------
    SDL_Texture* loadTexture(const std::string& path);
    SDL_Texture* getTexture(const std::string& key) const;
    void         registerTexture(const std::string& key, SDL_Texture* tex);

    // Procedural texture generators (used for placeholders)
    SDL_Texture* generateSolidTexture(Palette::Color color, int w = TEX_SIZE, int h = TEX_SIZE);
    SDL_Texture* generateCheckerTexture(Palette::Color a, Palette::Color b, int tileSize = 16);
    SDL_Texture* generateGradientTexture(Palette::Color top, Palette::Color bottom);
    SDL_Texture* generateBitmapFont();   // 96-char 8×8 font sheet

    // ---------- Sounds ----------
    Mix_Chunk* loadSound(const std::string& path);
    Mix_Chunk* getSound(const std::string& key) const;
    void       registerSound(const std::string& key, Mix_Chunk* chunk);
    Mix_Chunk* generateBeepSound(int frequency, int durationMs);

    // ---------- Music ----------
    Mix_Music* loadMusic(const std::string& path);
    Mix_Music* getMusic(const std::string& key) const;

    void clear();
    ~AssetManager();

private:
    AssetManager() = default;

    SDL_Renderer* m_renderer = nullptr;

    std::unordered_map<std::string, SDL_Texture*> m_textures;
    std::unordered_map<std::string, Mix_Chunk*>   m_sounds;
    std::unordered_map<std::string, Mix_Music*>   m_music;

    // Pixel helpers
    SDL_Surface* createSurface(int w, int h);
    void         setPixel(SDL_Surface* s, int x, int y, Palette::Color c);
};

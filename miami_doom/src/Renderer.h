#pragma once

#include <vector>
#include <SDL2/SDL.h>
#include "Utils.h"

class Map;
class Player;
class Enemy;
class Pickup;
class AssetManager;

struct SpriteEntry {
    double   distSq;
    double   worldX, worldY;
    SDL_Texture* tex;
    int      texW, texH;
    double   scale = 1.0;  // vertical scale modifier
};

class Renderer {
public:
    Renderer() = default;
    bool init(SDL_Renderer* sdlRenderer);
    void shutdown();

    void render(const Map& map,
                const Player& player,
                const std::vector<Enemy>& enemies,
                const std::vector<Pickup>& pickups,
                AssetManager& assets,
                double screenShake = 0.0,
                double damageFlash = 0.0);

    // Present the rendered frame
    void present(SDL_Renderer* sdlRenderer, double screenShake);

private:
    SDL_Renderer* m_sdl    = nullptr;
    SDL_Texture*  m_screen = nullptr;   // STREAMING texture for pixel writes

    std::vector<uint32_t> m_pixels;
    std::vector<double>   m_zBuf;

    void renderFloorCeiling(const Player& p, const Map& map);
    void renderWalls(const Player& p, const Map& map, AssetManager& assets);
    void renderSprites(const Player& p,
                       const std::vector<Enemy>& enemies,
                       const std::vector<Pickup>& pickups,
                       AssetManager& assets);
    void applyDamageFlash(double alpha);

    // Cache of raw pixel data per texture (to avoid SDL_QueryTexture every frame)
    struct TexCache {
        SDL_Texture* tex = nullptr;
        std::vector<uint32_t> pixels;
        int w = 0, h = 0;
    };
    std::vector<TexCache> m_texCache;
    const uint32_t* getTexPixels(SDL_Texture* tex, int& w, int& h);
    void invalidateTexCache();
};

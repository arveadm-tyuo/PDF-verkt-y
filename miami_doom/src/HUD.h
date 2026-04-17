#pragma once
#include <SDL2/SDL.h>
#include "Utils.h"

class Player;
class Weapon;
class AssetManager;

class HUD {
public:
    void render(SDL_Renderer* r,
                const Player& player,
                const Weapon& weapon,
                AssetManager& assets,
                int episode, int level,
                double screenShake);

private:
    void drawBar(SDL_Renderer* r, int x, int y, int w, int h,
                 int value, int maxValue,
                 Palette::Color fg, Palette::Color bg) const;

    void drawText(SDL_Renderer* r, AssetManager& assets,
                  const char* text, int x, int y,
                  Palette::Color color, int scale = 1) const;

    void drawFace(SDL_Renderer* r, AssetManager& assets, int healthPct) const;
    void drawKeys(SDL_Renderer* r, const Player& player) const;
    void drawNumber(SDL_Renderer* r, AssetManager& assets,
                    int value, int x, int y, Palette::Color color) const;
};

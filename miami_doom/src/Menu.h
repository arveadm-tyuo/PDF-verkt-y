#pragma once
#include <SDL2/SDL.h>
#include "Utils.h"

class AssetManager;
class Audio;

enum class MenuState { MAIN, OPTIONS, PAUSE, LEVEL_COMPLETE, GAME_OVER };

enum class MenuAction {
    NONE,
    START_NEW_GAME,
    RESUME,
    QUIT,
    GOTO_OPTIONS,
    BACK,
    NEXT_LEVEL,
    RETRY
};

struct LevelStats {
    int kills = 0, totalKills = 0;
    int items = 0, totalItems = 0;
    int secrets = 0, totalSecrets = 0;
    int timeSeconds = 0;
    int episode = 1, level = 1;
};

class Menu {
public:
    MenuState  state      = MenuState::MAIN;
    bool       visible    = false;

    // Options values (shared with Game)
    float sfxVolume   = 0.8f;
    float musicVolume = 0.7f;
    float mouseSens   = 0.002f;
    int   difficulty  = 1;

    MenuAction handleEvent(const SDL_Event& e, Audio& audio);
    void       render(SDL_Renderer* r, AssetManager& assets,
                      const LevelStats& stats, double animTime);
    void       update(double dt);

private:
    int    m_selected = 0;
    double m_animTime = 0.0;

    void renderMain         (SDL_Renderer* r, AssetManager& assets);
    void renderPause        (SDL_Renderer* r, AssetManager& assets);
    void renderOptions      (SDL_Renderer* r, AssetManager& assets);
    void renderLevelComplete(SDL_Renderer* r, AssetManager& assets, const LevelStats& s);
    void renderGameOver     (SDL_Renderer* r, AssetManager& assets);

    void drawSkyline(SDL_Renderer* r) const;
    void drawText(SDL_Renderer* r, AssetManager& assets,
                  const char* text, int x, int y,
                  Palette::Color color, int scale = 2) const;
    void drawMenuItem(SDL_Renderer* r, AssetManager& assets,
                      const char* text, int x, int y,
                      bool selected) const;
};

#pragma once

#include <vector>
#include <array>
#include <string>
#include <SDL2/SDL.h>

#include "Utils.h"
#include "AssetManager.h"
#include "Audio.h"
#include "Map.h"
#include "Player.h"
#include "Renderer.h"
#include "Enemy.h"
#include "Weapon.h"
#include "Pickup.h"
#include "Particle.h"
#include "HUD.h"
#include "Menu.h"

struct LevelDescriptor {
    std::string mapPath;
    std::string episodeName;
    int episode;
    int level;
};

enum class GamePhase { MENU, PLAYING, DEAD, WIN };

class Game {
public:
    bool init();
    void run();
    void shutdown();

private:
    // SDL handles
    SDL_Window*   m_window   = nullptr;
    SDL_Renderer* m_sdlRend  = nullptr;

    // Subsystems
    Audio         m_audio;
    Map           m_map;
    Player        m_player;
    Renderer      m_renderer;
    HUD           m_hud;
    Menu          m_menu;
    ParticleSystem m_particles;
    Weapon        m_weapon;

    std::vector<Enemy>  m_enemies;
    std::vector<Pickup> m_pickups;

    // Game state
    GamePhase m_phase        = GamePhase::MENU;
    int       m_levelIndex   = 0;   // 0–23
    int       m_kills        = 0;
    int       m_totalKills   = 0;
    int       m_secretsFound = 0;
    double    m_levelTime    = 0.0;
    double    m_screenShake  = 0.0;
    bool      m_exitTriggered = false;

    // Timing
    Uint64 m_lastTick = 0;
    double m_dtAccum  = 0.0;

    // Level table
    static const std::array<LevelDescriptor, TOTAL_LEVELS> LEVEL_TABLE;

    // Frame loop
    void update(double dt);
    void render();

    // Input state
    bool m_mouseCapture = false;
    bool m_fireHeld     = false;
    bool m_interactPressed = false;

    // Level management
    bool loadLevel(int index);
    void spawnEntities();
    void checkPickups();
    void checkLevelEnd();
    void advanceLevel();
    void startNewGame();
    void playerDied();

    // Asset setup
    void generatePlaceholderAssets();
    void tryLoadRealAssets();

    // Settings
    void loadSettings();
    void saveSettings();
};

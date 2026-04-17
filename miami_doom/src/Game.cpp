#include "Game.h"

#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <cstdio>

// ─────────────────────────────────────────────────────────────────────────────
// Level table (24 levels: 3 episodes × 8 maps)
// ─────────────────────────────────────────────────────────────────────────────
const std::array<LevelDescriptor, TOTAL_LEVELS> Game::LEVEL_TABLE = {{
    {"assets/maps/e1m1.map","Little Havana",1,1},
    {"assets/maps/e1m2.map","Little Havana",1,2},
    {"assets/maps/e1m3.map","Little Havana",1,3},
    {"assets/maps/e1m4.map","Little Havana",1,4},
    {"assets/maps/e1m5.map","Little Havana",1,5},
    {"assets/maps/e1m6.map","Little Havana",1,6},
    {"assets/maps/e1m7.map","Little Havana",1,7},
    {"assets/maps/e1m8.map","Little Havana",1,8},
    {"assets/maps/e2m1.map","The Strip",    2,1},
    {"assets/maps/e2m2.map","The Strip",    2,2},
    {"assets/maps/e2m3.map","The Strip",    2,3},
    {"assets/maps/e2m4.map","The Strip",    2,4},
    {"assets/maps/e2m5.map","The Strip",    2,5},
    {"assets/maps/e2m6.map","The Strip",    2,6},
    {"assets/maps/e2m7.map","The Strip",    2,7},
    {"assets/maps/e2m8.map","The Strip",    2,8},
    {"assets/maps/e3m1.map","Everglades",   3,1},
    {"assets/maps/e3m2.map","Everglades",   3,2},
    {"assets/maps/e3m3.map","Everglades",   3,3},
    {"assets/maps/e3m4.map","Everglades",   3,4},
    {"assets/maps/e3m5.map","Everglades",   3,5},
    {"assets/maps/e3m6.map","Everglades",   3,6},
    {"assets/maps/e3m7.map","Everglades",   3,7},
    {"assets/maps/e3m8.map","Everglades",   3,8},
}};

// ─────────────────────────────────────────────────────────────────────────────
bool Game::init() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS) < 0) {
        std::cerr << "[Game] SDL_Init failed: " << SDL_GetError() << "\n";
        return false;
    }

    int imgFlags = IMG_INIT_PNG | IMG_INIT_JPG;
    if (!(IMG_Init(imgFlags) & imgFlags)) {
        std::cerr << "[Game] IMG_Init failed: " << IMG_GetError() << "\n";
    }

    m_window = SDL_CreateWindow(
        "MIAMI DOOM",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!m_window) {
        std::cerr << "[Game] SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        return false;
    }

    m_sdlRend = SDL_CreateRenderer(m_window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!m_sdlRend) {
        // Fallback to software renderer
        m_sdlRend = SDL_CreateRenderer(m_window, -1, SDL_RENDERER_SOFTWARE);
        if (!m_sdlRend) {
            std::cerr << "[Game] SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
            return false;
        }
    }

    // Scale rendering to window size
    SDL_RenderSetLogicalSize(m_sdlRend, SCREEN_W, SCREEN_H);

    // Init subsystems
    AssetManager::instance().init(m_sdlRend);

    if (!m_audio.init()) {
        std::cerr << "[Game] Audio init failed (continuing without audio)\n";
    }

    if (!m_renderer.init(m_sdlRend)) {
        std::cerr << "[Game] Renderer init failed\n";
        return false;
    }

    generatePlaceholderAssets();
    tryLoadRealAssets();
    loadSettings();

    m_menu.state   = MenuState::MAIN;
    m_menu.visible = true;
    m_phase        = GamePhase::MENU;

    m_lastTick = SDL_GetPerformanceCounter();
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
void Game::generatePlaceholderAssets() {
    auto& A = AssetManager::instance();

    // Wall textures (4 variants)
    A.registerTexture("wall0", A.generateCheckerTexture(Palette::VICE_TEAL,   Palette::NIGHT_NAVY, 16));
    A.registerTexture("wall1", A.generateCheckerTexture(Palette::VICE_PURPLE, Palette::NIGHT_NAVY, 8));
    A.registerTexture("wall2", A.generateGradientTexture(Palette::VICE_TEAL,   Palette::VICE_PURPLE));
    A.registerTexture("wall3", A.generateGradientTexture(Palette::VICE_PURPLE, Palette::NIGHT_NAVY));

    // Door
    A.registerTexture("door",  A.generateCheckerTexture(Palette::HOT_ORANGE,  Palette::VICE_PURPLE, 12));

    // Enemy sprites (colored blocks on transparent)
    static const Palette::Color eColors[6] = {
        Palette::VICE_PINK,  Palette::HOT_ORANGE, Palette::VICE_PURPLE,
        Palette::VICE_TEAL,  Palette::OFF_WHITE,   Palette::BLOOD_RED
    };
    for (int i = 0; i < 6; ++i) {
        char key[16];
        std::snprintf(key, sizeof(key), "enemy%d", i);
        A.registerTexture(key, A.generateSolidTexture(eColors[i], 64, 64));
    }

    // Weapon sprites
    static const Palette::Color wColors[6] = {
        {}, Palette::OFF_WHITE, Palette::VICE_CYAN, Palette::VICE_PINK,
        Palette::HOT_ORANGE, Palette::VICE_PURPLE
    };
    for (int i = 1; i <= 5; ++i) {
        char key[16];
        std::snprintf(key, sizeof(key), "weapon%d", i);
        A.registerTexture(key, A.generateSolidTexture(wColors[i], 128, 96));
    }

    // HUD face sprites
    A.registerTexture("face_ok",    A.generateSolidTexture(Palette::VICE_CYAN,  32, 32));
    A.registerTexture("face_hurt",  A.generateSolidTexture(Palette::HOT_ORANGE, 32, 32));
    A.registerTexture("face_pain",  A.generateSolidTexture(Palette::BLOOD_RED,  32, 32));

    // Pickup sprites
    static const struct { const char* k; Palette::Color c; } pickups[] = {
        {"pickup_health_vial",  Palette::VICE_CYAN},
        {"pickup_medkit",       Palette::VICE_CYAN},
        {"pickup_armor_vest",   Palette::VICE_TEAL},
        {"pickup_armor_suit",   Palette::OFF_WHITE},
        {"pickup_ammo_pistol",  Palette::VICE_PINK},
        {"pickup_ammo_uzi",     Palette::HOT_ORANGE},
        {"pickup_ammo_shotgun", Palette::VICE_PURPLE},
        {"pickup_mega_health",  Palette::BLOOD_RED},
        {"pickup_invisibility", Palette::OFF_WHITE},
        {"pickup_rad_suit",     Palette::VICE_TEAL},
        {"pickup_backpack",     Palette::VICE_PURPLE},
        {"pickup_key_blue",     Palette::VICE_CYAN},
        {"pickup_key_red",      Palette::BLOOD_RED},
        {"pickup_key_yellow",   Palette::HOT_ORANGE},
    };
    for (const auto& pk : pickups)
        A.registerTexture(pk.k, A.generateSolidTexture(pk.c, 32, 32));

    // Bitmap font
    A.registerTexture("font", A.generateBitmapFont());

    // Placeholder sounds
    m_audio.preloadPlaceholders(A);
}

void Game::tryLoadRealAssets() {
    auto& A = AssetManager::instance();

    // Try loading real wall textures if they exist
    static const struct { const char* k; const char* p; } texFiles[] = {
        {"wall0", "assets/textures/wall_brick.png"},
        {"wall1", "assets/textures/wall_neon.png"},
        {"wall2", "assets/textures/wall_concrete.png"},
        {"wall3", "assets/textures/wall_panel.png"},
        {"door",  "assets/textures/door.png"},
    };
    for (const auto& t : texFiles) {
        SDL_Texture* tex = A.loadTexture(t.p);
        if (tex) A.registerTexture(t.k, tex);
    }

    // Real sounds
    m_audio.preloadFiles(A);
}

// ─────────────────────────────────────────────────────────────────────────────
void Game::run() {
    const double freq    = static_cast<double>(SDL_GetPerformanceFrequency());
    bool         running = true;
    SDL_Event    e;

    while (running) {
        Uint64 now     = SDL_GetPerformanceCounter();
        double elapsed = static_cast<double>(now - m_lastTick) / freq;
        if (elapsed > 0.1) elapsed = 0.1;   // cap to prevent spiral of death
        m_lastTick  = now;
        m_dtAccum  += elapsed;

        // Poll events
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) { running = false; break; }

            // Single-press keyboard events
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                SDL_Keycode k = e.key.keysym.sym;
                if (k == SDLK_ESCAPE && m_phase == GamePhase::PLAYING && !m_menu.visible) {
                    m_menu.state   = MenuState::PAUSE;
                    m_menu.visible = true;
                    SDL_SetRelativeMouseMode(SDL_FALSE);
                }
                if (k == SDLK_e) m_interactPressed = true;  // one-shot, consumed in update()
            }
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
                if (!m_mouseCapture && m_phase == GamePhase::PLAYING) {
                    m_mouseCapture = true;
                    SDL_SetRelativeMouseMode(SDL_TRUE);
                }
            }

            // Dispatch to menu if visible
            if (m_menu.visible) {
                MenuAction action = m_menu.handleEvent(e, m_audio);
                switch (action) {
                    case MenuAction::START_NEW_GAME:
                        startNewGame();
                        break;
                    case MenuAction::RESUME:
                        m_menu.visible = false;
                        if (m_mouseCapture) SDL_SetRelativeMouseMode(SDL_TRUE);
                        break;
                    case MenuAction::QUIT:
                        if (m_phase == GamePhase::PLAYING) {
                            m_menu.state = MenuState::MAIN;
                            m_phase      = GamePhase::MENU;
                        } else {
                            running = false;
                        }
                        break;
                    case MenuAction::NEXT_LEVEL:
                        advanceLevel();
                        m_menu.visible = false;
                        break;
                    case MenuAction::RETRY:
                        startNewGame();
                        break;
                    default: break;
                }
            }
        }

        // Fixed update
        int updates = 0;
        while (m_dtAccum >= FIXED_DT && updates < 4) {
            update(FIXED_DT);
            m_dtAccum -= FIXED_DT;
            ++updates;
        }

        render();
        SDL_RenderPresent(m_sdlRend);
    }
}



// ─────────────────────────────────────────────────────────────────────────────
void Game::update(double dt) {
    m_menu.update(dt);

    if (m_phase != GamePhase::PLAYING || m_menu.visible) return;

    const uint8_t* keys = SDL_GetKeyboardState(nullptr);

    // Mouse input
    int mouseRelX = 0, mouseRelY = 0;
    if (m_mouseCapture) {
        SDL_GetRelativeMouseState(&mouseRelX, &mouseRelY);
    }
    double mouseDX = mouseRelX * m_menu.mouseSens;

    m_player.update(dt, m_map, keys, mouseDX, 0.0);

    // Weapon switch (1-5 keys)
    static const SDL_Scancode weaponKeys[5] = {
        SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3,
        SDL_SCANCODE_4, SDL_SCANCODE_5
    };
    for (int i = 0; i < 5; ++i) {
        if (keys[weaponKeys[i]] && m_player.hasWeapon[i+1]) {
            if (m_weapon.weaponId != i+1) m_weapon.setWeapon(i+1);
        }
    }

    // Fire
    bool leftMouse = (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON(1)) != 0;
    bool fireKey   = keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL];
    bool firing    = leftMouse || fireKey;

    const WeaponDef& wDef = WEAPON_DEFS[static_cast<size_t>(m_weapon.weaponId)];
    if (firing && (wDef.isAutomatic || !m_fireHeld)) {
        m_weapon.fire(m_player, m_map, m_enemies, m_audio);
        m_particles.spawnMuzzleFlash();
        if (!wDef.isAutomatic) m_fireHeld = true;
    }
    if (!firing) m_fireHeld = false;

    // Interact (E key — one-shot from event loop)
    if (m_interactPressed) {
        m_interactPressed = false;
        m_player.tryInteract(m_map);

        // Secret wall check
        int fx = static_cast<int>(m_player.posX + m_player.dirX * 1.0);
        int fy = static_cast<int>(m_player.posY + m_player.dirY * 1.0);
        if (m_map.activateSecretWall(fx, fy)) ++m_secretsFound;
    }

    m_weapon.update(dt, m_player.bobCycle, firing);

    // Update map doors
    m_map.updateDoors(dt);

    // Update enemies
    for (auto& en : m_enemies) {
        bool wasAlive = !en.isDead();
        en.update(dt, m_player, m_map, m_audio);
        if (wasAlive && en.isDead()) {
            ++m_kills;
            m_player.score += ENEMY_TYPES[en.typeId].scoreValue;
            m_particles.spawnBloodSplat(en.pos.x, en.pos.y);
            if (en.typeId == 5) m_particles.spawnExplosion(en.pos.x, en.pos.y, 30);
        }
        // Enemy projectile damage
        if (en.firedProjectile) {
            double dx = m_player.posX - en.pos.x;
            double dy = m_player.posY - en.pos.y;
            double dist = std::sqrt(dx*dx + dy*dy);
            if (dist < ENEMY_TYPES[en.typeId].attackRange * 1.2) {
                m_player.takeDamage(ENEMY_TYPES[en.typeId].attackDamage);
                m_screenShake = 0.3;
                m_audio.playSound("player_hurt", 1.0f, 0);
            }
        }
    }

    // Update pickups
    checkPickups();

    // Particles
    m_particles.update(dt);

    // Screen shake decay
    if (m_screenShake > 0.0) m_screenShake -= dt * 2.0;
    else                      m_screenShake  = 0.0;

    // Level time
    m_levelTime += dt;

    // Check death
    if (m_player.isDead()) {
        playerDied();
    }

    // Check level exit
    checkLevelEnd();
}

// ─────────────────────────────────────────────────────────────────────────────
void Game::render() {
    SDL_SetRenderDrawColor(m_sdlRend, 0, 0, 0, 255);
    SDL_RenderClear(m_sdlRend);

    if (m_phase == GamePhase::PLAYING) {
        m_renderer.render(m_map, m_player, m_enemies, m_pickups,
                          AssetManager::instance(), m_screenShake,
                          m_player.damageFlash);
        m_renderer.present(m_sdlRend, m_screenShake);

        // Muzzle flash overlay
        if (m_particles.muzzleFlashTimer > 0.0) {
            SDL_SetRenderDrawBlendMode(m_sdlRend, SDL_BLENDMODE_BLEND);
            uint8_t fa = static_cast<uint8_t>(
                m_particles.muzzleFlashTimer / 0.06 * 60.0);
            SDL_SetRenderDrawColor(m_sdlRend,
                Palette::HOT_ORANGE.r, Palette::HOT_ORANGE.g,
                Palette::HOT_ORANGE.b, fa);
            SDL_Rect full = {0, 0, SCREEN_W, SCREEN_H - 56};
            SDL_RenderFillRect(m_sdlRend, &full);
            SDL_SetRenderDrawBlendMode(m_sdlRend, SDL_BLENDMODE_NONE);
        }

        m_weapon.render(m_sdlRend, AssetManager::instance(), SCREEN_W, SCREEN_H - 56);

        const auto& ld = LEVEL_TABLE[static_cast<size_t>(m_levelIndex)];
        m_hud.render(m_sdlRend, m_player, m_weapon,
                     AssetManager::instance(),
                     ld.episode, ld.level, m_screenShake);
    }

    if (m_menu.visible || m_phase == GamePhase::MENU) {
        LevelStats stats;
        stats.kills        = m_kills;
        stats.totalKills   = m_totalKills;
        stats.secrets      = m_secretsFound;
        stats.totalSecrets = m_map.secretCount;
        stats.timeSeconds  = static_cast<int>(m_levelTime);
        if (m_levelIndex < TOTAL_LEVELS) {
            stats.episode = LEVEL_TABLE[static_cast<size_t>(m_levelIndex)].episode;
            stats.level   = LEVEL_TABLE[static_cast<size_t>(m_levelIndex)].level;
        }
        m_menu.render(m_sdlRend, AssetManager::instance(), stats, m_levelTime);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
bool Game::loadLevel(int index) {
    if (index < 0 || index >= TOTAL_LEVELS) return false;
    m_levelIndex = index;

    const LevelDescriptor& ld = LEVEL_TABLE[static_cast<size_t>(index)];
    if (!m_map.load(ld.mapPath)) {
        std::cerr << "[Game] Failed to load map: " << ld.mapPath << "\n";
        return false;
    }

    m_kills        = 0;
    m_secretsFound = 0;
    m_levelTime    = 0.0;
    m_exitTriggered = false;
    m_enemies.clear();
    m_pickups.clear();
    m_particles.clear();

    spawnEntities();

    m_totalKills = static_cast<int>(m_enemies.size());

    // Respawn player at map start
    m_player.respawn(m_map.playerStart, m_map.playerStartAngle);

    // Music
    std::string musicKey = "music_e" + std::to_string(ld.episode);
    m_audio.playMusic("assets/sounds/e" + std::to_string(ld.episode) + "track.ogg");
    (void)musicKey;

    return true;
}

void Game::spawnEntities() {
    for (const auto& sp : m_map.spawns) {
        switch (sp.type) {
        case TileType::ENEMY_SPAWN: {
            Enemy en;
            en.init(sp.enemyTypeId, sp.pos);
            m_enemies.push_back(en);
            break;
        }
        case TileType::HEALTH: {
            Pickup pk;
            pk.init(PickupType::HEALTH_VIAL, sp.pos);
            m_pickups.push_back(pk);
            break;
        }
        case TileType::AMMO: {
            Pickup pk;
            pk.init(PickupType::AMMO_PISTOL, sp.pos);
            m_pickups.push_back(pk);
            break;
        }
        case TileType::KEY_BLUE: {
            Pickup pk; pk.init(PickupType::KEY_BLUE, sp.pos);   m_pickups.push_back(pk); break;
        }
        case TileType::KEY_RED: {
            Pickup pk; pk.init(PickupType::KEY_RED, sp.pos);    m_pickups.push_back(pk); break;
        }
        case TileType::KEY_YELLOW: {
            Pickup pk; pk.init(PickupType::KEY_YELLOW, sp.pos); m_pickups.push_back(pk); break;
        }
        case TileType::EXIT: {
            Pickup pk; pk.init(PickupType::EXIT_TRIGGER, sp.pos); m_pickups.push_back(pk); break;
        }
        default: break;
        }
    }
}

void Game::checkPickups() {
    for (auto& pk : m_pickups) {
        if (pk.collected) continue;
        pk.update(FIXED_DT);
        if (pk.type == PickupType::EXIT_TRIGGER) {
            double dx = m_player.posX - pk.pos.x;
            double dy = m_player.posY - pk.pos.y;
            if (dx*dx + dy*dy < 1.0*1.0) m_exitTriggered = true;
        } else {
            pk.tryCollect(m_player, m_audio);
        }
    }
}

void Game::checkLevelEnd() {
    if (m_exitTriggered) {
        m_audio.playSound("level_exit", 1.0f);

        LevelStats stats;
        stats.kills        = m_kills;
        stats.totalKills   = m_totalKills;
        stats.secrets      = m_secretsFound;
        stats.totalSecrets = m_map.secretCount;
        stats.timeSeconds  = static_cast<int>(m_levelTime);
        const auto& ld = LEVEL_TABLE[static_cast<size_t>(m_levelIndex)];
        stats.episode = ld.episode;
        stats.level   = ld.level;

        m_menu.state   = MenuState::LEVEL_COMPLETE;
        m_menu.visible = true;
        m_exitTriggered = false;
        SDL_SetRelativeMouseMode(SDL_FALSE);
    }
}

void Game::advanceLevel() {
    if (m_levelIndex + 1 >= TOTAL_LEVELS) {
        // Game complete
        m_menu.state   = MenuState::MAIN;
        m_menu.visible = true;
        m_phase        = GamePhase::MENU;
        return;
    }
    loadLevel(m_levelIndex + 1);
    m_phase        = GamePhase::PLAYING;
    m_menu.visible = false;
    m_mouseCapture = true;
    SDL_SetRelativeMouseMode(SDL_TRUE);
}

void Game::startNewGame() {
    m_player.health     = 100;
    m_player.armor      = 0;
    m_player.lives      = 3;
    m_player.score      = 0;
    m_player.hasKeyBlue = m_player.hasKeyRed = m_player.hasKeyYellow = false;
    for (int i = 0; i < 6; ++i) m_player.ammo[i] = 0;
    m_player.ammo[2] = 12;
    m_player.ammo[3] = 0;
    m_player.ammo[4] = 0;
    m_player.ammo[5] = 2;
    m_player.hasWeapon[1] = true;
    m_player.hasWeapon[2] = true;
    for (int i = 3; i <= 5; ++i) m_player.hasWeapon[i] = false;
    m_player.currentWeapon = 2;
    m_weapon.setWeapon(2);

    if (!loadLevel(0)) {
        std::cerr << "[Game] Failed to load E1M1\n";
        return;
    }
    m_phase        = GamePhase::PLAYING;
    m_menu.visible = false;
    m_mouseCapture = true;
    SDL_SetRelativeMouseMode(SDL_TRUE);
}

void Game::playerDied() {
    m_audio.playSound("player_hurt", 1.0f, 0);
    --m_player.lives;

    if (m_player.lives <= 0) {
        m_menu.state   = MenuState::GAME_OVER;
        m_menu.visible = true;
        m_phase        = GamePhase::DEAD;
        SDL_SetRelativeMouseMode(SDL_FALSE);
    } else {
        // Respawn at level start
        m_player.health = 100;
        m_player.armor  = 0;
        m_player.respawn(m_map.playerStart, m_map.playerStartAngle);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void Game::loadSettings() {
    std::ifstream f("settings.cfg");
    if (!f.is_open()) return;
    std::string line;
    while (std::getline(f, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::string v = line.substr(eq + 1);
        if (k == "sfx_vol")    { m_menu.sfxVolume   = std::stof(v); m_audio.setSfxVolume(m_menu.sfxVolume);     }
        if (k == "music_vol")  { m_menu.musicVolume = std::stof(v); m_audio.setMusicVolume(m_menu.musicVolume); }
        if (k == "mouse_sens") { m_menu.mouseSens   = std::stof(v); }
        if (k == "difficulty") { m_menu.difficulty  = std::stoi(v); }
    }
}

void Game::saveSettings() {
    std::ofstream f("settings.cfg");
    if (!f.is_open()) return;
    f << "sfx_vol="    << m_menu.sfxVolume   << "\n";
    f << "music_vol="  << m_menu.musicVolume  << "\n";
    f << "mouse_sens=" << m_menu.mouseSens    << "\n";
    f << "difficulty=" << m_menu.difficulty   << "\n";
}

// ─────────────────────────────────────────────────────────────────────────────
void Game::shutdown() {
    saveSettings();
    SDL_SetRelativeMouseMode(SDL_FALSE);
    m_audio.shutdown();
    m_renderer.shutdown();
    AssetManager::instance().clear();
    if (m_sdlRend) { SDL_DestroyRenderer(m_sdlRend); m_sdlRend = nullptr; }
    if (m_window)  { SDL_DestroyWindow(m_window);    m_window  = nullptr; }
    Mix_Quit();
    IMG_Quit();
    SDL_Quit();
}

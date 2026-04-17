#include "Menu.h"
#include "AssetManager.h"
#include "Audio.h"

#include <SDL2/SDL.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>

static void sdlColor(SDL_Renderer* r, Palette::Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

void Menu::update(double dt) { m_animTime += dt; }

void Menu::drawText(SDL_Renderer* r, AssetManager& assets,
                    const char* text, int x, int y,
                    Palette::Color color, int scale) const {
    SDL_Texture* font = assets.getTexture("font");
    if (!font || !text) return;
    const int GW = 8, GH = 8;
    SDL_SetTextureColorMod(font, color.r, color.g, color.b);
    int cx = x;
    for (const char* p = text; *p; ++p) {
        int ch = static_cast<unsigned char>(*p);
        if (ch < 32 || ch > 127) { cx += GW * scale; continue; }
        SDL_Rect src = {(ch - 32) * GW, 0, GW, GH};
        SDL_Rect dst = {cx, y, GW * scale, GH * scale};
        SDL_RenderCopy(r, font, &src, &dst);
        cx += GW * scale;
    }
    SDL_SetTextureColorMod(font, 255, 255, 255);
}

void Menu::drawMenuItem(SDL_Renderer* r, AssetManager& assets,
                        const char* text, int x, int y, bool selected) const {
    Palette::Color c = selected ? Palette::VICE_PINK : Palette::OFF_WHITE;
    if (selected) {
        // Pulse effect
        double pulse = std::abs(std::sin(m_animTime * 4.0));
        c.r = static_cast<uint8_t>(c.r * (0.7 + 0.3 * pulse));
        // Draw selector arrow
        drawText(r, assets, ">", x - 20, y, Palette::VICE_CYAN, 2);
    }
    drawText(r, assets, text, x, y, c, 2);
}

// ── Procedural Miami skyline ─────────────────────────────────────────────────
void Menu::drawSkyline(SDL_Renderer* r) const {
    // Sky gradient: navy → purple at horizon
    for (int y = 0; y < SCREEN_H; ++y) {
        double t = static_cast<double>(y) / SCREEN_H;
        uint8_t nr = static_cast<uint8_t>(Palette::NIGHT_NAVY.r + t * (Palette::VICE_PURPLE.r - Palette::NIGHT_NAVY.r) * 0.4);
        uint8_t ng = static_cast<uint8_t>(Palette::NIGHT_NAVY.g + t * (Palette::VICE_PURPLE.g - Palette::NIGHT_NAVY.g) * 0.4);
        uint8_t nb = static_cast<uint8_t>(Palette::NIGHT_NAVY.b + t * (Palette::VICE_PURPLE.b - Palette::NIGHT_NAVY.b) * 0.6);
        SDL_SetRenderDrawColor(r, nr, ng, nb, 255);
        SDL_RenderDrawLine(r, 0, y, SCREEN_W, y);
    }

    // Building silhouettes (hardcoded Miami-like shapes)
    struct Building { int x, w, h; };
    static const Building BUILDINGS[] = {
        {0,   40, 120}, {45,  30,  80}, {80,  50, 160}, {135, 20,  90},
        {160, 60, 200}, {225, 30, 130}, {260, 45, 170}, {310, 25, 100},
        {340, 70, 220}, {415, 40, 140}, {460, 55, 190}, {520, 30, 110},
        {555, 50, 150}, {610, 35, 180}, {650, 40, 130},
    };

    Palette::Color buildColor = {8, 8, 28, 255};
    sdlColor(r, buildColor);
    for (const auto& b : BUILDINGS) {
        SDL_Rect rect = {b.x, SCREEN_H - b.h, b.w, b.h};
        SDL_RenderFillRect(r, &rect);
    }

    // Neon window lights on buildings
    double flicker = 0.5 + 0.5 * std::sin(m_animTime * 3.0);
    uint8_t alpha = static_cast<uint8_t>(180 + static_cast<int>(flicker * 60));
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

    static const struct { int x, y; Palette::Color c; } WINDOWS[] = {
        {90,  SCREEN_H-140, Palette::VICE_CYAN},
        {170, SCREEN_H-180, Palette::VICE_PINK},
        {270, SCREEN_H-150, Palette::VICE_CYAN},
        {350, SCREEN_H-200, Palette::VICE_PINK},
        {465, SCREEN_H-170, Palette::VICE_TEAL},
        {570, SCREEN_H-130, Palette::VICE_PINK},
    };
    for (const auto& w : WINDOWS) {
        SDL_SetRenderDrawColor(r, w.c.r, w.c.g, w.c.b, alpha);
        SDL_Rect wr = {w.x, w.y, 4, 4};
        SDL_RenderFillRect(r, &wr);
    }
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

    // Neon reflection on ground (horizontal streaks)
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    sdlColor(r, {Palette::VICE_PINK.r, Palette::VICE_PINK.g, Palette::VICE_PINK.b, 40});
    for (int i = 0; i < 3; ++i)
        SDL_RenderDrawLine(r, 0, SCREEN_H - 10 - i*4, SCREEN_W, SCREEN_H - 10 - i*4);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
}

// ── Render sub-screens ───────────────────────────────────────────────────────
void Menu::renderMain(SDL_Renderer* r, AssetManager& assets) {
    drawSkyline(r);

    // Title
    double pulse = 0.8 + 0.2 * std::sin(m_animTime * 2.5);
    Palette::Color titleColor = {
        static_cast<uint8_t>(Palette::VICE_PINK.r * pulse),
        static_cast<uint8_t>(Palette::VICE_PINK.g * pulse),
        static_cast<uint8_t>(Palette::VICE_PINK.b),
        255
    };
    drawText(r, assets, "MIAMI DOOM", SCREEN_W/2 - 120, 60, titleColor, 3);

    // Tagline
    drawText(r, assets, "MIAMI, 1986.", SCREEN_W/2 - 80, 106, Palette::VICE_CYAN, 1);
    drawText(r, assets, "YOU ARE THE LAST LINE.", SCREEN_W/2 - 92, 118, Palette::VICE_TEAL, 1);

    // Menu items
    static const char* ITEMS[] = {"NEW GAME", "OPTIONS", "QUIT"};
    for (int i = 0; i < 3; ++i)
        drawMenuItem(r, assets, ITEMS[i], SCREEN_W/2 - 80, 200 + i * 32,
                     m_selected == i);
}

void Menu::renderPause(SDL_Renderer* r, AssetManager& assets) {
    // Semi-transparent overlay
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 160);
    SDL_Rect full = {0, 0, SCREEN_W, SCREEN_H};
    SDL_RenderFillRect(r, &full);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

    drawText(r, assets, "PAUSED", SCREEN_W/2 - 60, 140, Palette::VICE_PINK, 3);

    static const char* ITEMS[] = {"RESUME", "OPTIONS", "QUIT TO MENU"};
    for (int i = 0; i < 3; ++i)
        drawMenuItem(r, assets, ITEMS[i], SCREEN_W/2 - 80, 220 + i * 32,
                     m_selected == i);
}

void Menu::renderOptions(SDL_Renderer* r, AssetManager& assets) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 20, 200);
    SDL_Rect full = {0, 0, SCREEN_W, SCREEN_H};
    SDL_RenderFillRect(r, &full);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);

    drawText(r, assets, "OPTIONS", SCREEN_W/2 - 60, 80, Palette::VICE_PINK, 3);

    static const char* DIFF[] = {"TOURIST","COP","DETECTIVE","VICE SQUAD"};
    char buf[64];

    std::snprintf(buf, sizeof(buf), "SFX VOL:   %d%%", static_cast<int>(sfxVolume * 100));
    drawMenuItem(r, assets, buf, 120, 180, m_selected == 0);

    std::snprintf(buf, sizeof(buf), "MUSIC VOL: %d%%", static_cast<int>(musicVolume * 100));
    drawMenuItem(r, assets, buf, 120, 214, m_selected == 1);

    std::snprintf(buf, sizeof(buf), "DIFFICULTY: %s", DIFF[difficulty]);
    drawMenuItem(r, assets, buf, 120, 248, m_selected == 2);

    drawMenuItem(r, assets, "BACK", 120, 300, m_selected == 3);
}

void Menu::renderLevelComplete(SDL_Renderer* r, AssetManager& assets, const LevelStats& s) {
    drawSkyline(r);

    char buf[80];
    std::snprintf(buf, sizeof(buf), "LEVEL E%dM%d COMPLETE", s.episode, s.level);
    drawText(r, assets, buf, SCREEN_W/2 - static_cast<int>(std::strlen(buf))*8,
             60, Palette::VICE_PINK, 2);

    int yy = 140;
    auto pct = [](int a, int b) { return b > 0 ? a * 100 / b : 0; };

    std::snprintf(buf, sizeof(buf), "KILLS:   %3d%%", pct(s.kills, s.totalKills));
    drawText(r, assets, buf, 160, yy, Palette::VICE_CYAN, 2); yy += 28;

    std::snprintf(buf, sizeof(buf), "ITEMS:   %3d%%", pct(s.items, s.totalItems));
    drawText(r, assets, buf, 160, yy, Palette::VICE_CYAN, 2); yy += 28;

    std::snprintf(buf, sizeof(buf), "SECRETS: %3d%%", pct(s.secrets, s.totalSecrets));
    drawText(r, assets, buf, 160, yy, Palette::VICE_CYAN, 2); yy += 28;

    int m = s.timeSeconds / 60, sec = s.timeSeconds % 60;
    std::snprintf(buf, sizeof(buf), "TIME: %02d:%02d", m, sec);
    drawText(r, assets, buf, 160, yy + 16, Palette::OFF_WHITE, 2);

    drawMenuItem(r, assets, "CONTINUE", SCREEN_W/2 - 64, 360, true);
}

void Menu::renderGameOver(SDL_Renderer* r, AssetManager& assets) {
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    drawText(r, assets, "GAME OVER", SCREEN_W/2 - 90, 160, Palette::BLOOD_RED, 3);
    drawMenuItem(r, assets, "RETRY",        SCREEN_W/2 - 40, 270, m_selected == 0);
    drawMenuItem(r, assets, "QUIT TO MENU", SCREEN_W/2 - 80, 302, m_selected == 1);
}

void Menu::render(SDL_Renderer* r, AssetManager& assets,
                  const LevelStats& stats, [[maybe_unused]] double animTime) {
    switch (state) {
        case MenuState::MAIN:           renderMain(r, assets);               break;
        case MenuState::PAUSE:          renderPause(r, assets);              break;
        case MenuState::OPTIONS:        renderOptions(r, assets);            break;
        case MenuState::LEVEL_COMPLETE: renderLevelComplete(r, assets, stats); break;
        case MenuState::GAME_OVER:      renderGameOver(r, assets);           break;
    }
}

MenuAction Menu::handleEvent(const SDL_Event& e, Audio& audio) {
    if (e.type != SDL_KEYDOWN) return MenuAction::NONE;
    SDL_Keycode k = e.key.keysym.sym;

    auto numItems = [&]() {
        switch (state) {
            case MenuState::MAIN:    return 3;
            case MenuState::PAUSE:   return 3;
            case MenuState::OPTIONS: return 4;
            case MenuState::GAME_OVER: return 2;
            default: return 1;
        }
    };

    if (k == SDLK_UP   || k == SDLK_w) {
        m_selected = (m_selected - 1 + numItems()) % numItems();
        audio.playSound("item_pickup", 0.5f);
        return MenuAction::NONE;
    }
    if (k == SDLK_DOWN || k == SDLK_s) {
        m_selected = (m_selected + 1) % numItems();
        audio.playSound("item_pickup", 0.5f);
        return MenuAction::NONE;
    }

    if (k == SDLK_RETURN || k == SDLK_SPACE || k == SDLK_KP_ENTER) {
        if (state == MenuState::MAIN) {
            switch (m_selected) {
                case 0: m_selected = 0; return MenuAction::START_NEW_GAME;
                case 1: state = MenuState::OPTIONS; m_selected = 0; return MenuAction::GOTO_OPTIONS;
                case 2: return MenuAction::QUIT;
                default: break;
            }
        }
        if (state == MenuState::PAUSE) {
            switch (m_selected) {
                case 0: return MenuAction::RESUME;
                case 1: state = MenuState::OPTIONS; m_selected = 0; return MenuAction::GOTO_OPTIONS;
                case 2: state = MenuState::MAIN;    m_selected = 0; return MenuAction::QUIT;
                default: break;
            }
        }
        if (state == MenuState::OPTIONS) {
            if (m_selected == 3) {
                state = MenuState::MAIN; m_selected = 0;
                return MenuAction::BACK;
            }
        }
        if (state == MenuState::LEVEL_COMPLETE) return MenuAction::NEXT_LEVEL;
        if (state == MenuState::GAME_OVER) {
            if (m_selected == 0) return MenuAction::RETRY;
            state = MenuState::MAIN; m_selected = 0;
            return MenuAction::QUIT;
        }
    }

    if (k == SDLK_ESCAPE) {
        if (state == MenuState::PAUSE) return MenuAction::RESUME;
        if (state == MenuState::OPTIONS) {
            state = MenuState::MAIN; m_selected = 0;
            return MenuAction::BACK;
        }
    }

    // Options: left/right to change values
    if (state == MenuState::OPTIONS && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
        float dir = (k == SDLK_LEFT) ? -0.1f : 0.1f;
        if (m_selected == 0) sfxVolume   = std::max(0.0f, std::min(1.0f, sfxVolume   + dir));
        if (m_selected == 1) musicVolume = std::max(0.0f, std::min(1.0f, musicVolume + dir));
        if (m_selected == 2) {
            difficulty = std::max(0, std::min(3, difficulty + (k == SDLK_RIGHT ? 1 : -1)));
        }
        audio.setSfxVolume(sfxVolume);
        audio.setMusicVolume(musicVolume);
    }

    return MenuAction::NONE;
}

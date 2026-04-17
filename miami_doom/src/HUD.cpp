#include "HUD.h"
#include "Player.h"
#include "Weapon.h"
#include "AssetManager.h"

#include <SDL2/SDL.h>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <algorithm>

static void setColor(SDL_Renderer* r, Palette::Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

void HUD::drawBar(SDL_Renderer* r, int x, int y, int w, int h,
                  int value, int maxValue,
                  Palette::Color fg, Palette::Color bg) const {
    // Background
    setColor(r, bg);
    SDL_Rect bgRect = {x, y, w, h};
    SDL_RenderFillRect(r, &bgRect);

    // Foreground fill
    if (maxValue > 0) {
        int fillW = w * std::max(0, std::min(value, maxValue)) / maxValue;
        if (fillW > 0) {
            setColor(r, fg);
            SDL_Rect fgRect = {x, y, fillW, h};
            SDL_RenderFillRect(r, &fgRect);
        }
    }

    // Border
    setColor(r, Palette::OFF_WHITE);
    SDL_RenderDrawRect(r, &bgRect);
}

void HUD::drawText(SDL_Renderer* r, AssetManager& assets,
                   const char* text, int x, int y,
                   Palette::Color color, int scale) const {
    SDL_Texture* font = assets.getTexture("font");
    if (!font || !text) return;

    const int GLYPH_W = 8, GLYPH_H = 8;
    SDL_SetTextureColorMod(font, color.r, color.g, color.b);
    SDL_SetTextureAlphaMod(font, color.a);

    int cx = x;
    for (const char* p = text; *p; ++p) {
        int ch = static_cast<unsigned char>(*p);
        if (ch < 32 || ch > 127) { cx += GLYPH_W * scale; continue; }
        int idx = ch - 32;
        SDL_Rect src = {idx * GLYPH_W, 0, GLYPH_W, GLYPH_H};
        SDL_Rect dst = {cx, y, GLYPH_W * scale, GLYPH_H * scale};
        SDL_RenderCopy(r, font, &src, &dst);
        cx += GLYPH_W * scale;
    }

    SDL_SetTextureColorMod(font, 255, 255, 255);
    SDL_SetTextureAlphaMod(font, 255);
}

void HUD::drawNumber(SDL_Renderer* r, AssetManager& assets,
                     int value, int x, int y, Palette::Color color) const {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d", value);
    drawText(r, assets, buf, x, y, color, 2);
}

void HUD::drawFace(SDL_Renderer* r, AssetManager& assets, int healthPct) const {
    const char* key;
    if      (healthPct > 80) key = "face_ok";
    else if (healthPct > 60) key = "face_ok";
    else if (healthPct > 40) key = "face_hurt";
    else if (healthPct > 20) key = "face_hurt";
    else                     key = "face_pain";

    SDL_Texture* tex = assets.getTexture(key);
    if (!tex) return;

    // Centre of screen bottom strip
    int cx = SCREEN_W / 2 - 20;
    int cy = SCREEN_H - 50;
    SDL_Rect dst = {cx, cy, 40, 40};
    SDL_RenderCopy(r, tex, nullptr, &dst);
}

void HUD::drawKeys(SDL_Renderer* r, const Player& player) const {
    int kx = SCREEN_W - 70, ky = SCREEN_H - 36;
    const int SZ = 10, GAP = 14;

    // Blue key
    if (player.hasKeyBlue) {
        setColor(r, Palette::VICE_CYAN);
        SDL_Rect kr = {kx, ky, SZ, SZ};
        SDL_RenderFillRect(r, &kr);
    }
    // Red key
    if (player.hasKeyRed) {
        setColor(r, Palette::BLOOD_RED);
        SDL_Rect kr = {kx + GAP, ky, SZ, SZ};
        SDL_RenderFillRect(r, &kr);
    }
    // Yellow key
    if (player.hasKeyYellow) {
        setColor(r, Palette::HOT_ORANGE);
        SDL_Rect kr = {kx + GAP*2, ky, SZ, SZ};
        SDL_RenderFillRect(r, &kr);
    }
}

void HUD::render(SDL_Renderer* r,
                 const Player& player,
                 const Weapon& weapon,
                 AssetManager& assets,
                 int episode, int level,
                 [[maybe_unused]] double screenShake) {
    // ── Bottom strip background ──
    setColor(r, Palette::NIGHT_NAVY);
    SDL_Rect strip = {0, SCREEN_H - 56, SCREEN_W, 56};
    SDL_RenderFillRect(r, &strip);

    // Border line
    setColor(r, Palette::VICE_PURPLE);
    SDL_RenderDrawLine(r, 0, SCREEN_H - 56, SCREEN_W, SCREEN_H - 56);

    // ── Health bar ──
    Palette::Color hpDark  = {0, 80, 80, 255};
    drawBar(r, 8, SCREEN_H - 48, 120, 14,
            player.health, player.maxHealth,
            Palette::VICE_CYAN, hpDark);
    drawText(r, assets, "HP", 8, SCREEN_H - 56, Palette::VICE_CYAN);
    drawNumber(r, assets, player.health, 132, SCREEN_H - 48, Palette::VICE_CYAN);

    // ── Armor bar ──
    Palette::Color armDark = {30, 30, 60, 255};
    drawBar(r, 8, SCREEN_H - 28, 120, 10,
            player.armor, player.maxArmor,
            Palette::OFF_WHITE, armDark);
    drawText(r, assets, "ARM", 8, SCREEN_H - 18, Palette::OFF_WHITE);

    // ── Face ──
    int hp = (player.maxHealth > 0) ? (player.health * 100 / player.maxHealth) : 0;
    drawFace(r, assets, hp);

    // ── Ammo ──
    if (weapon.weaponId >= 1 && weapon.weaponId <= 5) {
        int ammo = (weapon.weaponId == 1) ? -1 :
                   player.ammo[static_cast<size_t>(weapon.weaponId)];
        if (ammo >= 0) {
            drawText(r, assets, "AMM", SCREEN_W - 160, SCREEN_H - 56, Palette::VICE_PINK);
            drawNumber(r, assets, ammo, SCREEN_W - 160, SCREEN_H - 44, Palette::VICE_PINK);
        } else {
            drawText(r, assets, "MELEE", SCREEN_W - 168, SCREEN_H - 44, Palette::VICE_PINK);
        }
    }

    // ── Keys ──
    drawKeys(r, player);

    // ── Level indicator ──
    char lvlBuf[16];
    std::snprintf(lvlBuf, sizeof(lvlBuf), "E%dM%d", episode, level);
    drawText(r, assets, lvlBuf, SCREEN_W / 2 - 20, SCREEN_H - 56, Palette::OFF_WHITE);

    // ── Damage flash overlay (full screen red tint) ──
    if (player.damageFlash > 0.0) {
        uint8_t alpha = static_cast<uint8_t>(
            std::min(1.0, player.damageFlash / 0.3) * 120.0);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, Palette::BLOOD_RED.r, Palette::BLOOD_RED.g,
                               Palette::BLOOD_RED.b, alpha);
        SDL_Rect full = {0, 0, SCREEN_W, SCREEN_H - 56};
        SDL_RenderFillRect(r, &full);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    }
}

#pragma once

#include <array>
#include <string>
#include <vector>
#include <SDL2/SDL.h>
#include "Utils.h"

class Map;
class Player;
class Enemy;
class Audio;
class AssetManager;

struct WeaponDef {
    const char* name;
    int    damagePerHit;
    int    ammoPerShot;
    double fireRate;      // shots per second
    double spread;        // radians
    int    pellets;       // 1 for most, 7 for shotgun
    bool   isAutomatic;
    bool   isMelee;
    int    maxAmmo;
    const char* spriteKey;
    const char* soundShoot;
    const char* soundEmpty;
};

static const WeaponDef WEAPON_DEFS[6] = {
    // 0: placeholder
    {"",                   0,  0, 0.0,   0.0,  1, false, false,   0,  "",              "",               ""},
    // 1: Brass Knuckles
    {"Brass Knuckles",    35,  0, 1.5,   0.0,  1, false, true,    0,  "weapon1",       "punch",          ""},
    // 2: .357 Snubnose
    {".357 Snubnose",     15,  1, 2.0,   0.02, 1, false, false,  50,  "weapon2",       "pistol_fire",    "empty_click"},
    // 3: M1911 Hardballer
    {"M1911 Hardballer",  20,  1, 3.0,   0.015,1, false, false,  50,  "weapon3",       "pistol_fire",    "empty_click"},
    // 4: Micro Uzi
    {"Micro Uzi",          8,  1, 10.0,  0.05, 1, true,  false, 200,  "weapon4",       "uzi_fire",       "empty_click"},
    // 5: Mossberg 500
    {"Mossberg 500",       9,  1, 1.2,   0.06, 7, false, false,  20,  "weapon5",       "shotgun_fire",   "empty_click"},
};

// Animation frames per weapon state
enum class WeaponAnim { IDLE, RAISE, LOWER, FIRE };

class Weapon {
public:
    int         weaponId  = 2;  // 1-5
    WeaponAnim  anim      = WeaponAnim::IDLE;
    double      animTimer = 0.0;
    double      bobOffset = 0.0;  // vertical pixel offset

    void        setWeapon(int id);
    bool        canFire() const;
    void        fire(Player& player, Map& map, std::vector<Enemy>& enemies, Audio& audio);
    void        update(double dt, double bobCycle, bool triggerHeld);
    void        render(SDL_Renderer* r, AssetManager& assets, int screenW, int screenH) const;

private:
    double      m_fireCooldown  = 0.0;
    double      m_raiseProgress = 1.0;  // 0=hidden,1=fully raised

    int hitscan(Player& player, Map& map, std::vector<Enemy>& enemies,
                double extraAngle) const;
    void meleePunch(Player& player, std::vector<Enemy>& enemies, Audio& audio) const;
};

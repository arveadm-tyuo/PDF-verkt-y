#include "Weapon.h"
#include "Player.h"
#include "Map.h"
#include "Enemy.h"
#include "Audio.h"
#include "AssetManager.h"

#include <SDL2/SDL.h>
#include <cmath>
#include <random>
#include <algorithm>

static std::mt19937 s_rng{42};

void Weapon::setWeapon(int id) {
    if (id < 1 || id > 5) return;
    weaponId        = id;
    anim            = WeaponAnim::RAISE;
    animTimer       = 0.0;
    m_raiseProgress = 0.0;
    m_fireCooldown  = 0.0;
}

bool Weapon::canFire() const {
    return m_fireCooldown <= 0.0 && anim != WeaponAnim::RAISE;
}

void Weapon::update(double dt, double bobCycle, [[maybe_unused]] bool triggerHeld) {
    if (m_fireCooldown > 0.0) m_fireCooldown -= dt;

    bobOffset = std::sin(bobCycle) * 8.0;

    if (anim == WeaponAnim::RAISE) {
        m_raiseProgress += dt * 4.0;
        if (m_raiseProgress >= 1.0) { m_raiseProgress = 1.0; anim = WeaponAnim::IDLE; }
    }
    if (anim == WeaponAnim::FIRE) {
        animTimer -= dt;
        if (animTimer <= 0.0) anim = WeaponAnim::IDLE;
    }
}

// ── Hitscan ray (with proper audio reference) ──────────────────────────────
static int doHitscan(int weaponId, Player& player, Map& map,
                     std::vector<Enemy>& enemies, double extraAngle, Audio& audio) {
    const WeaponDef& def = WEAPON_DEFS[static_cast<size_t>(weaponId)];
    double angle   = std::atan2(player.dirY, player.dirX) + extraAngle;
    double rDirX   = std::cos(angle);
    double rDirY   = std::sin(angle);
    double cx = player.posX, cy = player.posY;
    const double STEP = 0.05, MAX_DIST = 22.0;

    for (double d = 0.0; d < MAX_DIST; d += STEP) {
        cx += rDirX * STEP;
        cy += rDirY * STEP;
        TileType t = map.getTile(static_cast<int>(cx), static_cast<int>(cy));
        if (t == TileType::WALL || t == TileType::SECRET_WALL) break;

        for (auto& e : enemies) {
            if (e.isDead()) continue;
            double ex = e.pos.x - cx, ey = e.pos.y - cy;
            if (ex*ex + ey*ey < 0.3*0.3) {
                e.takeDamage(def.damagePerHit, audio);
                return def.damagePerHit;
            }
        }
    }
    return 0;
}

void Weapon::fire(Player& player, Map& map, std::vector<Enemy>& enemies, Audio& audio) {
    if (!canFire()) return;
    if (weaponId < 1 || weaponId > 5) return;

    const WeaponDef& def = WEAPON_DEFS[static_cast<size_t>(weaponId)];

    if (def.isMelee) {
        audio.playSound("punch", 0.8f);
        double px = player.posX, py = player.posY;
        for (auto& e : enemies) {
            if (e.isDead()) continue;
            double ex = e.pos.x - px, ey = e.pos.y - py;
            double dist = std::sqrt(ex*ex + ey*ey);
            if (dist > 1.5) continue;
            double dot = (ex*player.dirX + ey*player.dirY) / dist;
            if (dot > std::cos(PI / 3.0)) e.takeDamage(def.damagePerHit, audio);
        }
        m_fireCooldown = 1.0 / def.fireRate;
        anim = WeaponAnim::FIRE; animTimer = 0.25;
        return;
    }

    if (player.ammo[static_cast<size_t>(weaponId)] <= 0) {
        audio.playSound(def.soundEmpty, 0.7f);
        return;
    }
    player.ammo[static_cast<size_t>(weaponId)] -= def.ammoPerShot;
    if (player.ammo[static_cast<size_t>(weaponId)] < 0)
        player.ammo[static_cast<size_t>(weaponId)] = 0;

    std::uniform_real_distribution<double> sp(-def.spread, def.spread);
    for (int i = 0; i < def.pellets; ++i)
        doHitscan(weaponId, player, map, enemies, (def.pellets > 1 ? sp(s_rng) : 0.0), audio);

    audio.playSound(def.soundShoot, 1.0f);
    m_fireCooldown = 1.0 / def.fireRate;
    anim = WeaponAnim::FIRE; animTimer = 0.12;
}

void Weapon::render(SDL_Renderer* r, AssetManager& assets, int screenW, int screenH) const {
    if (m_raiseProgress < 0.05) return;
    if (weaponId < 1 || weaponId > 5) return;

    SDL_Texture* tex = assets.getTexture(WEAPON_DEFS[static_cast<size_t>(weaponId)].spriteKey);
    if (!tex) return;

    int tw = 160, th = 160;
    SDL_QueryTexture(tex, nullptr, nullptr, &tw, &th);

    int drawH = screenH / 3;
    int drawW = (th > 0) ? drawH * tw / th : drawH;

    int yBase = static_cast<int>(screenH - drawH * m_raiseProgress + bobOffset);
    int xBase = screenW / 2 - drawW / 2;
    if (anim == WeaponAnim::FIRE) yBase -= 6;

    SDL_Rect dst = {xBase, yBase, drawW, drawH};
    SDL_RenderCopy(r, tex, nullptr, &dst);
}

#pragma once
#include "Utils.h"

class Player;
class Audio;
class AssetManager;

enum class PickupType {
    HEALTH_VIAL,     // +10 HP
    MEDKIT,          // +25 HP
    ARMOR_VEST,      // +50 armor
    ARMOR_SUIT,      // +100 armor
    AMMO_PISTOL,     // +20 ammo for weapons 2&3
    AMMO_UZI,        // +50 ammo for weapon 4
    AMMO_SHOTGUN,    // +10 ammo for weapon 5
    MEGA_HEALTH,     // +100 HP, can exceed max
    INVISIBILITY,    // 30s power-up
    RAD_SUIT,        // 60s rad resistance
    BACKPACK,        // doubles max ammo
    KEY_BLUE,
    KEY_RED,
    KEY_YELLOW,
    EXIT_TRIGGER
};

class Pickup {
public:
    Vec2d      pos;
    PickupType type;
    bool       collected = false;
    double     bobPhase  = 0.0;

    void init(PickupType t, Vec2d p);
    void update(double dt);
    bool tryCollect(Player& player, Audio& audio);

    const char* spriteKey() const;
};

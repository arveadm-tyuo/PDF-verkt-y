#pragma once

#include <array>
#include "Utils.h"

class Map;

class Player {
public:
    // Position and orientation
    double posX = 8.0, posY = 8.0;
    double dirX = 1.0, dirY = 0.0;       // normalized direction
    double planeX = 0.0, planeY = 0.577; // camera plane, |plane| = tan(FOV/2)

    // Stats
    int health    = 100;
    int maxHealth = 100;
    int armor     = 0;
    int maxArmor  = 200;
    int lives     = 3;
    int score     = 0;

    // Keys
    bool hasKeyBlue   = false;
    bool hasKeyRed    = false;
    bool hasKeyYellow = false;

    // Weapons and ammo: [0]=unused, [1]=knuckles, [2]=snubnose, [3]=m1911, [4]=uzi, [5]=shotgun
    int currentWeapon = 2;
    std::array<int, 6> ammo = {0, 0, 12, 8, 0, 2};
    std::array<int, 6> maxAmmo = {0, 0, 50, 50, 100, 20};
    bool hasWeapon[6] = {false, true, true, false, false, false};

    // Power-ups
    double invisibilityTimer = 0.0;
    double radSuitTimer      = 0.0;
    bool   backpackCollected = false;

    // Animation state
    double bobCycle   = 0.0;
    bool   isMoving   = false;
    bool   isSprinting = false;

    // Damage flash
    double damageFlash = 0.0;

    void update(double dt, const Map& map,
                const uint8_t* keys, double mouseDX, double mouseDY);

    void takeDamage(int amount);
    void heal(int amount);
    void addArmor(int amount);
    bool isDead() const { return health <= 0; }

    // Attempt to open door in front of player
    bool tryInteract(Map& map);

    // Respawn at given position
    void respawn(Vec2d pos, double angle);

private:
    void move(double dx, double dy, const Map& map);
    bool collides(double nx, double ny, const Map& map) const;
    void rotate(double angle);
};

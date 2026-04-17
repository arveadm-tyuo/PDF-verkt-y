#include "Player.h"
#include "Map.h"

#include <SDL2/SDL.h>
#include <cmath>
#include <algorithm>

void Player::update(double dt, const Map& map,
                    const uint8_t* keys, double mouseDX, [[maybe_unused]] double mouseDY) {
    isSprinting = (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]);
    double speed = MOVE_SPEED * dt * (isSprinting ? SPRINT_MULT : 1.0);

    double dx = 0.0, dy = 0.0;

    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) {
        dx += dirX * speed;
        dy += dirY * speed;
    }
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) {
        dx -= dirX * speed;
        dy -= dirY * speed;
    }
    if (keys[SDL_SCANCODE_A]) {
        dx += dirY * speed;   // strafe left
        dy -= dirX * speed;
    }
    if (keys[SDL_SCANCODE_D]) {
        dx -= dirY * speed;   // strafe right
        dy += dirX * speed;
    }

    isMoving = (dx != 0.0 || dy != 0.0);

    if (isMoving) {
        move(dx, dy, map);
        bobCycle += dt * (isSprinting ? 7.0 : 5.0);
    }

    // Keyboard rotation
    if (keys[SDL_SCANCODE_LEFT])  rotate(-ROT_SPEED * dt);
    if (keys[SDL_SCANCODE_RIGHT]) rotate( ROT_SPEED * dt);

    // Mouse look
    if (std::abs(mouseDX) > 0.0001) {
        rotate(mouseDX);
    }

    // Timers
    if (invisibilityTimer > 0.0) invisibilityTimer -= dt;
    if (radSuitTimer      > 0.0) radSuitTimer      -= dt;
    if (damageFlash       > 0.0) damageFlash        -= dt;
}

void Player::rotate(double angle) {
    double cosA = std::cos(angle);
    double sinA = std::sin(angle);

    double oldDirX = dirX;
    dirX  = dirX  * cosA - dirY  * sinA;
    dirY  = oldDirX * sinA + dirY  * cosA;

    double oldPlaneX = planeX;
    planeX = planeX * cosA - planeY * sinA;
    planeY = oldPlaneX * sinA + planeY * cosA;
}

void Player::move(double dx, double dy, const Map& map) {
    if (!collides(posX + dx, posY, map)) posX += dx;
    if (!collides(posX, posY + dy, map)) posY += dy;
}

bool Player::collides(double nx, double ny, const Map& map) const {
    // Check 4 corners of bounding box
    static const double corners[4][2] = {
        { PLAYER_RADIUS,  PLAYER_RADIUS},
        {-PLAYER_RADIUS,  PLAYER_RADIUS},
        { PLAYER_RADIUS, -PLAYER_RADIUS},
        {-PLAYER_RADIUS, -PLAYER_RADIUS}
    };
    for (auto& c : corners) {
        int tx = static_cast<int>(nx + c[0]);
        int ty = static_cast<int>(ny + c[1]);
        if (!map.isPassable(tx, ty)) {
            // Also allow through open doors
            const DoorState* ds = map.getDoor(tx, ty);
            if (!ds || ds->progress < 0.8f) return true;
        }
    }
    return false;
}

void Player::takeDamage(int amount) {
    if (amount <= 0) return;
    if (armor > 0) {
        int absorbed = std::min(armor, amount / 2);
        armor  -= absorbed;
        amount -= absorbed;
    }
    health -= amount;
    if (health < 0) health = 0;
    damageFlash = 0.3;
}

void Player::heal(int amount) {
    health = std::min(health + amount, maxHealth);
}

void Player::addArmor(int amount) {
    armor = std::min(armor + amount, maxArmor);
}

bool Player::tryInteract(Map& map) {
    // Try tiles 1.0 unit in front of player
    int fx = static_cast<int>(posX + dirX * 1.0);
    int fy = static_cast<int>(posY + dirY * 1.0);
    return map.tryOpenDoor(fx, fy, *this);
}

void Player::respawn(Vec2d pos, double angle) {
    posX = pos.x;
    posY = pos.y;

    double cosA = std::cos(angle);
    double sinA = std::sin(angle);
    dirX   =  cosA;
    dirY   =  sinA;
    planeX = -sinA * 0.577;
    planeY =  cosA * 0.577;

    health    = 100;
    armor     = 0;
    damageFlash = 0.0;
    invisibilityTimer = 0.0;
}

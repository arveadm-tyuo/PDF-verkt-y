#include "Enemy.h"
#include "Player.h"
#include "Map.h"
#include "Audio.h"

#include <cmath>
#include <algorithm>

void Enemy::init(int type, Vec2d startPos) {
    typeId = std::max(0, std::min(5, type));
    pos    = startPos;
    hp     = ENEMY_TYPES[typeId].hp;
    state  = EnemyState::IDLE;
    m_stateTimer  = 0.0;
    m_attackTimer = 0.0;
    m_painTimer   = 0.0;
    m_phase2      = false;
    firedProjectile = false;

    // Default patrol: circle current position
    patrolPoints = {
        Vec2d{startPos.x + 0.8, startPos.y},
        Vec2d{startPos.x,       startPos.y + 0.8},
        Vec2d{startPos.x - 0.8, startPos.y},
        Vec2d{startPos.x,       startPos.y - 0.8},
    };
    patrolIdx = 0;
}

double Enemy::distTo(const Player& p) const {
    double dx = p.posX - pos.x;
    double dy = p.posY - pos.y;
    return std::sqrt(dx*dx + dy*dy);
}

bool Enemy::hasLineOfSight(const Player& p, const Map& map) const {
    double dx = p.posX - pos.x;
    double dy = p.posY - pos.y;
    double dist = std::sqrt(dx*dx + dy*dy);
    if (dist < 0.01) return true;

    double stepX = dx / dist * 0.15;
    double stepY = dy / dist * 0.15;
    int steps = static_cast<int>(dist / 0.15);
    double cx = pos.x, cy = pos.y;

    for (int i = 0; i < steps; ++i) {
        cx += stepX; cy += stepY;
        TileType t = map.getTile(static_cast<int>(cx), static_cast<int>(cy));
        if (t == TileType::WALL || t == TileType::SECRET_WALL) return false;
    }
    return true;
}

const char* Enemy::spriteKey() const {
    return ENEMY_TYPES[typeId].spriteName;
}

void Enemy::update(double dt, Player& player, const Map& map, Audio& audio) {
    if (state == EnemyState::DEAD) return;

    firedProjectile = false;

    // Boss phase 2 check
    if (typeId == 5 && !m_phase2 && hp <= ENEMY_TYPES[5].hp / 2) {
        m_phase2 = true;
    }

    switch (state) {
        case EnemyState::IDLE:   updateIdle(dt, player, map, audio);   break;
        case EnemyState::ALERT:  updateAlert(dt, player, map);         break;
        case EnemyState::PURSUE: updatePursue(dt, player, map, audio); break;
        case EnemyState::ATTACK: updateAttack(dt, player, map, audio); break;
        case EnemyState::PAIN:   updatePain(dt);                       break;
        default: break;
    }
}

void Enemy::updateIdle(double dt, Player& player, const Map& map, Audio& audio) {
    const EnemyTypeDef& def = ENEMY_TYPES[typeId];
    double dist = distTo(player);

    // Check if player is in sight
    if (dist < def.sightRange && hasLineOfSight(player, map)) {
        state = EnemyState::ALERT;
        m_stateTimer = 0.5;
        audio.playSound("enemy_alert", 1.0f);
        return;
    }

    // Patrol between waypoints
    if (!patrolPoints.empty()) {
        Vec2d target = patrolPoints[static_cast<size_t>(patrolIdx)];
        double dx = target.x - pos.x;
        double dy = target.y - pos.y;
        double d  = std::sqrt(dx*dx + dy*dy);
        if (d < 0.2) {
            patrolIdx = (patrolIdx + 1) % static_cast<int>(patrolPoints.size());
        } else {
            moveToward(target, def.speed * 0.5 * dt, map);
            angle = std::atan2(dy, dx);
        }
    }
}

void Enemy::updateAlert(double dt, Player& player, const Map& /*map*/) {
    m_stateTimer -= dt;
    // Spin toward player
    double dx = player.posX - pos.x;
    double dy = player.posY - pos.y;
    angle = std::atan2(dy, dx);

    if (m_stateTimer <= 0.0) {
        state = EnemyState::PURSUE;
    }
}

void Enemy::updatePursue(double dt, Player& player, const Map& map, Audio& audio) {
    const EnemyTypeDef& def = ENEMY_TYPES[typeId];
    double dist = distTo(player);

    // Lost sight?
    if (dist > def.sightRange * 1.5 || !hasLineOfSight(player, map)) {
        m_stateTimer += dt;
        if (m_stateTimer > 3.0) {
            state = EnemyState::IDLE;
            m_stateTimer = 0.0;
            return;
        }
    } else {
        m_stateTimer = 0.0;
    }

    // In attack range?
    if (dist <= def.attackRange && hasLineOfSight(player, map)) {
        state = EnemyState::ATTACK;
        m_attackTimer = 0.0;
        return;
    }

    // Move toward player
    double speed = def.speed * dt * (m_phase2 ? 1.7 : 1.0);
    Vec2d target{player.posX, player.posY};
    moveToward(target, speed, map);

    double dx = player.posX - pos.x;
    double dy = player.posY - pos.y;
    angle = std::atan2(dy, dx);

    (void)audio;
}

void Enemy::updateAttack(double dt, Player& player, const Map& map, Audio& audio) {
    const EnemyTypeDef& def = ENEMY_TYPES[typeId];
    double dist = distTo(player);

    // If out of range or no LoS, return to pursuit
    if (dist > def.attackRange * 1.2 || !hasLineOfSight(player, map)) {
        state = EnemyState::PURSUE;
        return;
    }

    double cooldown = def.attackCooldown * (m_phase2 ? 0.55 : 1.0);
    m_attackTimer += dt;
    if (m_attackTimer >= cooldown) {
        m_attackTimer = 0.0;

        // Deal damage to player (direct melee or ranged)
        if (typeId == 3 || typeId == 5 || typeId == 1) {
            // Ranged: fire projectile marker
            double dx = player.posX - pos.x;
            double dy = player.posY - pos.y;
            double d  = std::sqrt(dx*dx + dy*dy);
            if (d > 0.01) projectileDir = Vec2d{dx/d, dy/d};
            firedProjectile = true;
        } else {
            // Direct damage at melee range
            if (dist <= def.attackRange) {
                player.takeDamage(def.attackDamage * (m_phase2 ? 2 : 1));
            }
        }
        audio.playSound("enemy_attack", 0.8f);
    }
}

void Enemy::updatePain(double dt) {
    m_painTimer -= dt;
    if (m_painTimer <= 0.0) {
        state = EnemyState::PURSUE;
    }
}

void Enemy::takeDamage(int dmg, Audio& audio) {
    if (state == EnemyState::DEAD) return;
    hp -= dmg;
    if (hp <= 0) {
        hp    = 0;
        state = EnemyState::DEAD;
        audio.playSound("enemy_death", 1.0f);
    } else {
        state        = EnemyState::PAIN;
        m_painTimer  = 0.3;
        audio.playSound("enemy_hurt", 0.9f);
    }
}

void Enemy::moveToward(Vec2d target, double speed, const Map& map) {
    double dx = target.x - pos.x;
    double dy = target.y - pos.y;
    double d  = std::sqrt(dx*dx + dy*dy);
    if (d < 0.01) return;

    double nx = pos.x + (dx/d) * speed;
    double ny = pos.y + (dy/d) * speed;

    int ix = static_cast<int>(nx), iy = static_cast<int>(pos.y);
    int jx = static_cast<int>(pos.x), jy = static_cast<int>(ny);

    if (map.isPassable(ix, iy)) pos.x = nx;
    if (map.isPassable(jx, jy)) pos.y = ny;
}

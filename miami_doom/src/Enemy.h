#pragma once

#include <string>
#include <vector>
#include "Utils.h"

class Map;
class Player;
class Audio;

enum class EnemyState {
    IDLE,
    ALERT,
    PURSUE,
    ATTACK,
    PAIN,
    DEAD
};

struct EnemyTypeDef {
    const char* name;
    int    hp;
    double speed;          // map units/s
    double attackRange;    // map units
    int    attackDamage;
    double attackCooldown; // seconds
    double sightRange;     // map units
    int    scoreValue;
    const char* spriteName;
};

// 6 enemy types (indices 0–5)
static const EnemyTypeDef ENEMY_TYPES[6] = {
    // 0: Street Punk
    {"Street Punk",       20,  1.8, 1.2, 10, 1.0,  8.0,  100, "enemy0"},
    // 1: Coke Runner
    {"Coke Runner",       40,  1.5, 8.0, 15, 1.5,  10.0, 200, "enemy1"},
    // 2: Vice Enforcer
    {"Vice Enforcer",     70,  1.2, 9.0, 12, 0.15, 11.0, 300, "enemy2"},
    // 3: Cartel Bruiser
    {"Cartel Bruiser",    50,  2.2, 7.0, 18, 1.2,  10.0, 250, "enemy3"},
    // 4: Colombian Lieutenant
    {"Colombian Lt.",    100,  2.8, 1.5, 25, 0.8,  12.0, 400, "enemy4"},
    // 5: Cartel Boss
    {"Cartel Boss",      400,  1.6, 9.0, 40, 0.8,  14.0, 2000,"enemy5"},
};

class Enemy {
public:
    Vec2d      pos;
    double     angle   = 0.0;
    EnemyState state   = EnemyState::IDLE;
    int        typeId  = 0;
    int        hp      = 20;

    // Patrol
    std::vector<Vec2d> patrolPoints;
    int                patrolIdx = 0;

    void init(int type, Vec2d startPos);
    void update(double dt, Player& player, const Map& map, Audio& audio);
    void takeDamage(int dmg, Audio& audio);

    bool isDead() const { return state == EnemyState::DEAD; }
    bool hasLineOfSight(const Player& p, const Map& map) const;

    const char* spriteKey() const;

    // Projectile fire direction (for ranged enemies)
    Vec2d projectileDir = {0.0, 0.0};
    bool  firedProjectile = false;

private:
    double m_stateTimer  = 0.0;
    double m_attackTimer = 0.0;
    double m_painTimer   = 0.0;
    bool   m_phase2      = false;  // boss second phase

    void updateIdle   (double dt, Player&, const Map&, Audio&);
    void updateAlert  (double dt, Player&, const Map&);
    void updatePursue (double dt, Player&, const Map&, Audio&);
    void updateAttack (double dt, Player&, const Map&, Audio&);
    void updatePain   (double dt);

    void moveToward(Vec2d target, double speed, const Map& map);
    double distTo(const Player& p) const;
};

#pragma once

#include <array>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "Utils.h"

// Forward declaration
class Player;

struct DoorState {
    bool   open     = false;
    float  progress = 0.0f;   // 0=closed, 1=fully open
    float  timer    = 0.0f;   // auto-close timer
    bool   locked   = false;
    TileType keyRequired = TileType::FLOOR;  // FLOOR = no key required
};

struct SpawnPoint {
    Vec2d    pos;
    TileType type;   // ENEMY_SPAWN, HEALTH, AMMO, KEY_*, EXIT
    int      enemyTypeId = 0;  // if enemy spawn
};

class Map {
public:
    // Metadata (populated by load())
    std::string name;
    int         episode = 1;
    int         level   = 1;
    std::string musicFile;
    uint8_t     fogR = 107, fogG = 63, fogB = 160;
    double      fogStart = 4.0, fogEnd = 16.0;

    // Player start
    Vec2d  playerStart;
    double playerStartAngle = 0.0;

    // Spawns (enemies, pickups, etc.)
    std::vector<SpawnPoint> spawns;

    // Secrets
    int secretCount = 0;

    bool load(const std::string& path);

    // Tile access
    TileType getTile(int x, int y) const;
    void     setTile(int x, int y, TileType t);
    bool     isPassable(int x, int y) const;

    // Doors
    DoorState* getDoor(int x, int y);
    const DoorState* getDoor(int x, int y) const;
    bool tryOpenDoor(int x, int y, const Player& player);
    void updateDoors(double dt);

    // Secrets
    bool activateSecretWall(int x, int y);
    const std::unordered_set<int>& secretWalls() const { return m_secretWalls; }

    // Wall texture index (0–7) based on tile position
    int wallTexture(int x, int y) const;

    // Key doors
    bool hasDoorAt(int x, int y) const;

private:
    std::array<TileType, MAP_SIZE * MAP_SIZE> m_grid{};
    std::unordered_map<int, DoorState>         m_doors;
    std::unordered_set<int>                    m_secretWalls;

    static int key(int x, int y) { return y * MAP_SIZE + x; }
    bool parseTile(char c, int x, int y);
    bool parseHexColor(const std::string& hex, uint8_t& r, uint8_t& g, uint8_t& b);
};

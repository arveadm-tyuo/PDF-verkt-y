#include "Map.h"
#include "Player.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <cstdlib>

bool Map::load(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[Map] Cannot open: " << path << "\n";
        return false;
    }

    m_grid.fill(TileType::FLOOR);
    m_doors.clear();
    m_secretWalls.clear();
    spawns.clear();
    secretCount = 0;

    std::string line;
    int row = 0;
    bool inGrid = false;

    while (std::getline(file, line)) {
        // Strip comments
        auto ci = line.find('#');
        if (ci != std::string::npos) line = line.substr(0, ci);
        if (line.empty()) continue;

        // Check for key=value header lines
        if (!inGrid) {
            auto eq = line.find(' ');
            if (eq != std::string::npos) {
                std::string k = line.substr(0, eq);
                std::string v = line.substr(eq + 1);
                // Trim whitespace from value
                while (!v.empty() && (v.back() == '\r' || v.back() == ' ')) v.pop_back();

                if (k == "name")       { name = v; continue; }
                if (k == "episode")    { episode = std::stoi(v); continue; }
                if (k == "level")      { level = std::stoi(v); continue; }
                if (k == "music")      { musicFile = v; continue; }
                if (k == "fog_start")  { fogStart = std::stod(v); continue; }
                if (k == "fog_end")    { fogEnd   = std::stod(v); continue; }
                if (k == "fog_color")  {
                    parseHexColor(v, fogR, fogG, fogB);
                    continue;
                }
            }

            // If the line contains only map characters, switch to grid mode
            bool isGridLine = true;
            for (char c : line) {
                if (c == '\r' || c == '\n') continue;
                if (std::string("W.PEDKHAXSdkBRY012345 ").find(c) == std::string::npos) {
                    isGridLine = false;
                    break;
                }
            }
            if (isGridLine && line.find('W') != std::string::npos) {
                inGrid = true;
            } else if (!inGrid) {
                continue;
            }
        }

        // Parse grid row
        if (row >= MAP_SIZE) break;

        // Trim trailing whitespace/CR
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' '))
            line.pop_back();

        for (int col = 0; col < MAP_SIZE && col < static_cast<int>(line.size()); ++col) {
            parseTile(line[static_cast<size_t>(col)], col, row);
        }
        ++row;
    }

    return true;
}

bool Map::parseTile(char c, int x, int y) {
    TileType t = TileType::FLOOR;
    bool handled = true;

    switch (c) {
        case 'W': t = TileType::WALL;        break;
        case '.': t = TileType::FLOOR;       break;
        case 'P':
            playerStart = Vec2d{x + 0.5, y + 0.5};
            playerStartAngle = 0.0;
            t = TileType::FLOOR;
            break;
        case 'E': {
            SpawnPoint sp;
            sp.pos = Vec2d{x + 0.5, y + 0.5};
            sp.type = TileType::ENEMY_SPAWN;
            sp.enemyTypeId = 0;  // default: Street Punk
            spawns.push_back(sp);
            t = TileType::FLOOR;
            break;
        }
        case '1': case '2': case '3': case '4': case '5': {
            SpawnPoint sp;
            sp.pos = Vec2d{x + 0.5, y + 0.5};
            sp.type = TileType::ENEMY_SPAWN;
            sp.enemyTypeId = c - '0';
            spawns.push_back(sp);
            t = TileType::FLOOR;
            break;
        }
        case 'D': {
            t = TileType::DOOR;
            DoorState ds;
            m_doors[key(x, y)] = ds;
            break;
        }
        case 'B': {  // Blue key door
            t = TileType::DOOR_BLUE;
            DoorState ds;
            ds.locked = true;
            ds.keyRequired = TileType::KEY_BLUE;
            m_doors[key(x, y)] = ds;
            break;
        }
        case 'R': {  // Red key door
            t = TileType::DOOR_RED;
            DoorState ds;
            ds.locked = true;
            ds.keyRequired = TileType::KEY_RED;
            m_doors[key(x, y)] = ds;
            break;
        }
        case 'Y': {  // Yellow key door
            t = TileType::DOOR_YELLOW;
            DoorState ds;
            ds.locked = true;
            ds.keyRequired = TileType::KEY_YELLOW;
            m_doors[key(x, y)] = ds;
            break;
        }
        case 'k': {  // Blue key pickup
            SpawnPoint sp;
            sp.pos = Vec2d{x + 0.5, y + 0.5};
            sp.type = TileType::KEY_BLUE;
            spawns.push_back(sp);
            t = TileType::FLOOR;
            break;
        }
        case 'r': {  // Red key pickup
            SpawnPoint sp;
            sp.pos = Vec2d{x + 0.5, y + 0.5};
            sp.type = TileType::KEY_RED;
            spawns.push_back(sp);
            t = TileType::FLOOR;
            break;
        }
        case 'y': {  // Yellow key pickup
            SpawnPoint sp;
            sp.pos = Vec2d{x + 0.5, y + 0.5};
            sp.type = TileType::KEY_YELLOW;
            spawns.push_back(sp);
            t = TileType::FLOOR;
            break;
        }
        case 'H': {  // Health pickup
            SpawnPoint sp;
            sp.pos = Vec2d{x + 0.5, y + 0.5};
            sp.type = TileType::HEALTH;
            spawns.push_back(sp);
            t = TileType::FLOOR;
            break;
        }
        case 'A': {  // Ammo pickup
            SpawnPoint sp;
            sp.pos = Vec2d{x + 0.5, y + 0.5};
            sp.type = TileType::AMMO;
            spawns.push_back(sp);
            t = TileType::FLOOR;
            break;
        }
        case 'X': {  // Exit
            SpawnPoint sp;
            sp.pos = Vec2d{x + 0.5, y + 0.5};
            sp.type = TileType::EXIT;
            spawns.push_back(sp);
            t = TileType::FLOOR;
            break;
        }
        case 'S': {  // Secret wall
            t = TileType::SECRET_WALL;
            m_secretWalls.insert(key(x, y));
            ++secretCount;
            break;
        }
        default:
            t = TileType::FLOOR;
            handled = false;
            break;
    }

    m_grid[static_cast<size_t>(key(x, y))] = t;
    return handled;
}

TileType Map::getTile(int x, int y) const {
    if (x < 0 || y < 0 || x >= MAP_SIZE || y >= MAP_SIZE)
        return TileType::WALL;
    return m_grid[static_cast<size_t>(key(x, y))];
}

void Map::setTile(int x, int y, TileType t) {
    if (x < 0 || y < 0 || x >= MAP_SIZE || y >= MAP_SIZE) return;
    m_grid[static_cast<size_t>(key(x, y))] = t;
}

bool Map::isPassable(int x, int y) const {
    TileType t = getTile(x, y);
    return t == TileType::FLOOR    ||
           t == TileType::HEALTH   ||
           t == TileType::AMMO     ||
           t == TileType::KEY_BLUE ||
           t == TileType::KEY_RED  ||
           t == TileType::KEY_YELLOW||
           t == TileType::EXIT;
}

DoorState* Map::getDoor(int x, int y) {
    auto it = m_doors.find(key(x, y));
    return it != m_doors.end() ? &it->second : nullptr;
}

const DoorState* Map::getDoor(int x, int y) const {
    auto it = m_doors.find(key(x, y));
    return it != m_doors.end() ? &it->second : nullptr;
}

bool Map::tryOpenDoor(int x, int y, const Player& player) {
    DoorState* ds = getDoor(x, y);
    if (!ds) return false;

    if (ds->locked) {
        TileType needed = ds->keyRequired;
        bool hasKey = false;
        if (needed == TileType::KEY_BLUE   && player.hasKeyBlue)   hasKey = true;
        if (needed == TileType::KEY_RED    && player.hasKeyRed)    hasKey = true;
        if (needed == TileType::KEY_YELLOW && player.hasKeyYellow) hasKey = true;
        if (!hasKey) return false;
        ds->locked = false;
    }

    ds->open  = true;
    ds->timer = 4.0f;  // auto-close after 4 seconds
    return true;
}

void Map::updateDoors(double dt) {
    const float DOOR_SPEED = 2.0f;  // 0→1 in 0.5s
    for (auto& [k, ds] : m_doors) {
        if (ds.open) {
            ds.progress = std::min(1.0f, ds.progress + static_cast<float>(dt) * DOOR_SPEED);
            ds.timer -= static_cast<float>(dt);
            if (ds.timer <= 0.0f && ds.progress >= 1.0f) {
                ds.open     = false;
                ds.timer    = 0.0f;
            }
        } else {
            ds.progress = std::max(0.0f, ds.progress - static_cast<float>(dt) * DOOR_SPEED);
        }
    }
}

bool Map::activateSecretWall(int x, int y) {
    int k_ = key(x, y);
    if (m_secretWalls.count(k_) == 0) return false;
    setTile(x, y, TileType::FLOOR);
    m_secretWalls.erase(k_);
    return true;
}

bool Map::hasDoorAt(int x, int y) const {
    TileType t = getTile(x, y);
    return t == TileType::DOOR    ||
           t == TileType::DOOR_BLUE ||
           t == TileType::DOOR_RED  ||
           t == TileType::DOOR_YELLOW;
}

int Map::wallTexture(int x, int y) const {
    // Simple deterministic texture assignment based on position
    return (x * 3 + y * 7) % 4;
}

bool Map::parseHexColor(const std::string& hex, uint8_t& r, uint8_t& g, uint8_t& b) {
    std::string h = hex;
    if (h.size() > 0 && h[0] == '#') h = h.substr(1);
    if (h.size() != 6) return false;
    r = static_cast<uint8_t>(std::stoul(h.substr(0, 2), nullptr, 16));
    g = static_cast<uint8_t>(std::stoul(h.substr(2, 2), nullptr, 16));
    b = static_cast<uint8_t>(std::stoul(h.substr(4, 2), nullptr, 16));
    return true;
}

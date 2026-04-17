#pragma once

#include <cmath>
#include <cstdint>
#include <algorithm>

// Screen
constexpr int SCREEN_W = 640;
constexpr int SCREEN_H = 480;

// Map
constexpr int MAP_SIZE = 64;
constexpr int TEX_SIZE = 64;

// Math
constexpr double PI       = 3.14159265358979323846;
constexpr double TWO_PI   = 2.0 * PI;
constexpr double FOV      = PI / 3.0;   // 60 degrees
constexpr double HALF_FOV = FOV / 2.0;

// Game
constexpr int TARGET_FPS       = 60;
constexpr double FIXED_DT      = 1.0 / TARGET_FPS;
constexpr int EPISODES         = 3;
constexpr int LEVELS_PER_EP    = 8;
constexpr int TOTAL_LEVELS     = EPISODES * LEVELS_PER_EP;
constexpr double PLAYER_RADIUS = 0.3;
constexpr double MOVE_SPEED    = 3.0;   // map units/s
constexpr double ROT_SPEED     = 2.5;   // rad/s (keyboard)
constexpr double SPRINT_MULT   = 1.7;

// Miami Vice colour palette (as raw RGBA components for flexibility)
namespace Palette {
    struct Color { uint8_t r, g, b, a; };

    constexpr Color VICE_PINK    = {255, 110, 199, 255};
    constexpr Color VICE_CYAN    = {  0, 255, 255, 255};
    constexpr Color VICE_PURPLE  = {107,  63, 160, 255};
    constexpr Color VICE_TEAL    = {  0, 155, 119, 255};
    constexpr Color NIGHT_NAVY   = { 13,  13,  43, 255};
    constexpr Color HOT_ORANGE   = {255, 107,  53, 255};
    constexpr Color OFF_WHITE    = {240, 234, 214, 255};
    constexpr Color BLOOD_RED    = {204,   0,   0, 255};
    constexpr Color TRANSPARENT  = {  0,   0,   0,   0};
}

// Tile types
enum class TileType : uint8_t {
    FLOOR        = 0,
    WALL         = 1,
    DOOR         = 2,
    PLAYER_START = 3,
    ENEMY_SPAWN  = 4,
    KEY_BLUE     = 5,
    KEY_RED      = 6,
    KEY_YELLOW   = 7,
    HEALTH       = 8,
    AMMO         = 9,
    EXIT         = 10,
    SECRET_WALL  = 11,
    DOOR_BLUE    = 12,
    DOOR_RED     = 13,
    DOOR_YELLOW  = 14
};

enum class Difficulty { EASY = 0, NORMAL = 1, HARD = 2, NIGHTMARE = 3 };

// Simple 2D vectors
struct Vec2d {
    double x = 0.0, y = 0.0;

    Vec2d() = default;
    Vec2d(double x_, double y_) : x(x_), y(y_) {}

    Vec2d  operator+(const Vec2d& o) const { return {x+o.x, y+o.y}; }
    Vec2d  operator-(const Vec2d& o) const { return {x-o.x, y-o.y}; }
    Vec2d  operator*(double s)       const { return {x*s,   y*s};   }
    double dot(const Vec2d& o)       const { return x*o.x + y*o.y;  }
    double length()                  const { return std::sqrt(x*x + y*y); }
    double lengthSq()                const { return x*x + y*y; }
    Vec2d  normalized()              const {
        double l = length();
        return l > 1e-9 ? Vec2d{x/l, y/l} : Vec2d{0,0};
    }
};

struct Vec2i { int x = 0, y = 0; };

// Utilities
inline double clampd(double v, double lo, double hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

inline double lerpd(double a, double b, double t) {
    return a + (b - a) * t;
}

inline uint32_t packRGBA(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) <<  8) |
           (static_cast<uint32_t>(b));
}

inline void unpackRGBA(uint32_t c, uint8_t& r, uint8_t& g, uint8_t& b, uint8_t& a) {
    a = static_cast<uint8_t>((c >> 24) & 0xFF);
    r = static_cast<uint8_t>((c >> 16) & 0xFF);
    g = static_cast<uint8_t>((c >>  8) & 0xFF);
    b = static_cast<uint8_t>( c        & 0xFF);
}

inline uint32_t applyFog(uint32_t pixel,
                         uint8_t fr, uint8_t fg_c, uint8_t fb,
                         double t) {
    uint8_t r, g, b, a;
    unpackRGBA(pixel, r, g, b, a);
    if (a == 0) return pixel;
    r = static_cast<uint8_t>(lerpd(r, fr,   t));
    g = static_cast<uint8_t>(lerpd(g, fg_c, t));
    b = static_cast<uint8_t>(lerpd(b, fb,   t));
    return packRGBA(r, g, b, a);
}

inline uint32_t darken(uint32_t pixel, double factor) {
    uint8_t r, g, b, a;
    unpackRGBA(pixel, r, g, b, a);
    r = static_cast<uint8_t>(r * factor);
    g = static_cast<uint8_t>(g * factor);
    b = static_cast<uint8_t>(b * factor);
    return packRGBA(r, g, b, a);
}

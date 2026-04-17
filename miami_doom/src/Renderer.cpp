#include "Renderer.h"
#include "Map.h"
#include "Player.h"
#include "Enemy.h"
#include "Pickup.h"
#include "AssetManager.h"

#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>

bool Renderer::init(SDL_Renderer* sdlRenderer) {
    m_sdl = sdlRenderer;

    m_screen = SDL_CreateTexture(sdlRenderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        SCREEN_W, SCREEN_H);

    if (!m_screen) {
        std::cerr << "[Renderer] SDL_CreateTexture failed: " << SDL_GetError() << "\n";
        return false;
    }

    m_pixels.assign(static_cast<size_t>(SCREEN_W * SCREEN_H), 0xFF000000u);
    m_zBuf.assign(static_cast<size_t>(SCREEN_W), 0.0);
    return true;
}

void Renderer::shutdown() {
    if (m_screen) { SDL_DestroyTexture(m_screen); m_screen = nullptr; }
    m_texCache.clear();
}

// ─────────────────────────────────────────────────────
// Texture pixel cache – avoids repeated SDL_LockTexture
// ─────────────────────────────────────────────────────
const uint32_t* Renderer::getTexPixels(SDL_Texture* tex, int& w, int& h) {
    for (auto& tc : m_texCache) {
        if (tc.tex == tex) { w = tc.w; h = tc.h; return tc.pixels.data(); }
    }
    // Cache miss – lock & copy
    int tw = 0, th = 0;
    SDL_QueryTexture(tex, nullptr, nullptr, &tw, &th);

    TexCache tc;
    tc.tex = tex;
    tc.w   = tw;
    tc.h   = th;
    tc.pixels.resize(static_cast<size_t>(tw * th));

    void* rawPixels = nullptr;
    int   pitch     = 0;
    if (SDL_LockTexture(tex, nullptr, &rawPixels, &pitch) == 0) {
        // Copy row-by-row in case pitch != tw*4
        for (int row = 0; row < th; ++row) {
            std::memcpy(tc.pixels.data() + row * tw,
                        static_cast<uint8_t*>(rawPixels) + row * pitch,
                        static_cast<size_t>(tw) * 4);
        }
        SDL_UnlockTexture(tex);
    }

    m_texCache.push_back(std::move(tc));
    w = tw; h = th;
    return m_texCache.back().pixels.data();
}

void Renderer::invalidateTexCache() {
    m_texCache.clear();
}

// ─────────────────────────────────────────────────────
// Floor & Ceiling (flat-coloured)
// ─────────────────────────────────────────────────────
void Renderer::renderFloorCeiling(const Player& /*p*/, const Map& map) {
    // Ceiling – dark navy with slight purple tint
    uint32_t ceilColor = packRGBA(
        static_cast<uint8_t>(Palette::NIGHT_NAVY.r + 8),
        static_cast<uint8_t>(Palette::NIGHT_NAVY.g + 4),
        static_cast<uint8_t>(Palette::NIGHT_NAVY.b + 20));

    // Floor – plain night navy
    uint32_t floorColor = packRGBA(
        Palette::NIGHT_NAVY.r,
        Palette::NIGHT_NAVY.g,
        Palette::NIGHT_NAVY.b);

    // Apply fog tint based on map fog colour
    double fogT = 0.35;
    ceilColor  = applyFog(ceilColor,  map.fogR, map.fogG, map.fogB, fogT);
    floorColor = applyFog(floorColor, map.fogR, map.fogG, map.fogB, fogT * 0.5);

    int half = SCREEN_H / 2;
    for (int y = 0; y < half; ++y) {
        uint32_t* row = m_pixels.data() + y * SCREEN_W;
        for (int x = 0; x < SCREEN_W; ++x) row[x] = ceilColor;
    }
    for (int y = half; y < SCREEN_H; ++y) {
        uint32_t* row = m_pixels.data() + y * SCREEN_W;
        for (int x = 0; x < SCREEN_W; ++x) row[x] = floorColor;
    }
}

// ─────────────────────────────────────────────────────
// DDA Wall Raycasting
// ─────────────────────────────────────────────────────
void Renderer::renderWalls(const Player& p, const Map& map, AssetManager& assets) {
    // Wall texture keys (4 variants)
    static const char* wallKeys[4] = {
        "wall0", "wall1", "wall2", "wall3"
    };
    SDL_Texture* wallTex[4];
    for (int i = 0; i < 4; ++i) {
        wallTex[i] = assets.getTexture(wallKeys[i]);
    }
    SDL_Texture* doorTex = assets.getTexture("door");

    for (int col = 0; col < SCREEN_W; ++col) {
        // ── Ray direction ──
        double cameraX = 2.0 * col / SCREEN_W - 1.0;
        double rayDirX = p.dirX + p.planeX * cameraX;
        double rayDirY = p.dirY + p.planeY * cameraX;

        int mapX = static_cast<int>(p.posX);
        int mapY = static_cast<int>(p.posY);

        // Avoid division by zero
        double deltaDistX = (std::abs(rayDirX) < 1e-20) ? 1e30 : std::abs(1.0 / rayDirX);
        double deltaDistY = (std::abs(rayDirY) < 1e-20) ? 1e30 : std::abs(1.0 / rayDirY);

        int stepX, stepY;
        double sideDistX, sideDistY;

        if (rayDirX < 0) { stepX = -1; sideDistX = (p.posX - mapX)       * deltaDistX; }
        else             { stepX =  1; sideDistX = (mapX + 1.0 - p.posX) * deltaDistX; }
        if (rayDirY < 0) { stepY = -1; sideDistY = (p.posY - mapY)       * deltaDistY; }
        else             { stepY =  1; sideDistY = (mapY + 1.0 - p.posY) * deltaDistY; }

        bool      hit  = false;
        int       side = 0;          // 0=X wall, 1=Y wall
        bool      isDoor = false;
        float     doorProgress = 0.0f;
        SDL_Texture* hitTex = nullptr;

        // ── DDA march ──
        for (int step = 0; step < MAP_SIZE * 2 && !hit; ++step) {
            if (sideDistX < sideDistY) {
                sideDistX += deltaDistX;
                mapX      += stepX;
                side       = 0;
            } else {
                sideDistY += deltaDistY;
                mapY      += stepY;
                side       = 1;
            }

            TileType tile = map.getTile(mapX, mapY);

            if (tile == TileType::WALL || tile == TileType::SECRET_WALL) {
                hit    = true;
                hitTex = wallTex[map.wallTexture(mapX, mapY)];
            } else if (map.hasDoorAt(mapX, mapY)) {
                // Advance ray to door midpoint
                double perpMid;
                if (side == 0) perpMid = sideDistX - deltaDistX + deltaDistX * 0.5;
                else           perpMid = sideDistY - deltaDistY + deltaDistY * 0.5;

                // Hit position at midpoint
                double wallXmid;
                if (side == 0) wallXmid = p.posY + perpMid * rayDirY;
                else           wallXmid = p.posX + perpMid * rayDirX;
                wallXmid -= std::floor(wallXmid);

                const DoorState* ds = map.getDoor(mapX, mapY);
                float prog = ds ? ds->progress : 0.0f;

                if (wallXmid > static_cast<double>(prog)) {
                    // Ray hits closed part of door
                    hit          = true;
                    isDoor       = true;
                    doorProgress = prog;
                    hitTex       = doorTex;
                    // Adjust sideDist to midpoint
                    if (side == 0) sideDistX = sideDistX - deltaDistX + deltaDistX * 0.5;
                    else           sideDistY = sideDistY - deltaDistY + deltaDistY * 0.5;
                }
                // else: ray passes through open door, continue march
            }
        }

        if (!hit) {
            m_zBuf[static_cast<size_t>(col)] = 1e30;
            continue;
        }

        // ── Perpendicular wall distance (fisheye correction) ──
        double perpWallDist;
        if (side == 0) perpWallDist = sideDistX - deltaDistX;
        else           perpWallDist = sideDistY - deltaDistY;
        if (perpWallDist < 0.001) perpWallDist = 0.001;

        m_zBuf[static_cast<size_t>(col)] = perpWallDist;

        // ── Wall slice dimensions ──
        int lineHeight = static_cast<int>(SCREEN_H / perpWallDist);
        int drawStart  = std::max(0, SCREEN_H / 2 - lineHeight / 2);
        int drawEnd    = std::min(SCREEN_H - 1, SCREEN_H / 2 + lineHeight / 2);

        // ── Texture U coordinate ──
        double wallX;
        if (side == 0) wallX = p.posY + perpWallDist * rayDirY;
        else           wallX = p.posX + perpWallDist * rayDirX;
        wallX -= std::floor(wallX);

        // Shift for door opening
        if (isDoor) wallX -= static_cast<double>(doorProgress);
        if (wallX < 0.0) wallX += 1.0;

        int texX = static_cast<int>(wallX * TEX_SIZE);
        if (side == 0 && rayDirX > 0) texX = TEX_SIZE - texX - 1;
        if (side == 1 && rayDirY < 0) texX = TEX_SIZE - texX - 1;
        texX = std::max(0, std::min(TEX_SIZE - 1, texX));

        // ── Fog parameters ──
        double fogT = clampd((perpWallDist - map.fogStart) / (map.fogEnd - map.fogStart), 0.0, 1.0);
        double sideD = (side == 1) ? 0.70 : 1.0;  // Y-walls darker

        // ── Draw wall column ──
        int tw = TEX_SIZE, th = TEX_SIZE;
        const uint32_t* texPix = hitTex ? getTexPixels(hitTex, tw, th) : nullptr;
        int actualTexX = (tw > 0) ? (texX * tw / TEX_SIZE) : 0;

        double step_tex = static_cast<double>(th) / lineHeight;
        double texPos   = (drawStart - SCREEN_H / 2 + lineHeight / 2) * step_tex;

        for (int y = drawStart; y <= drawEnd; ++y) {
            int ty = static_cast<int>(texPos) % th;
            if (ty < 0) ty += th;
            texPos += step_tex;

            uint32_t pix;
            if (texPix) {
                pix = texPix[static_cast<size_t>(ty * tw + actualTexX)];
                // Ensure full alpha
                pix |= 0xFF000000u;
            } else {
                // Fallback: solid teal wall
                pix = packRGBA(Palette::VICE_TEAL.r, Palette::VICE_TEAL.g, Palette::VICE_TEAL.b);
            }

            // Darken Y-walls
            pix = darken(pix, sideD);
            // Apply distance fog
            pix = applyFog(pix, map.fogR, map.fogG, map.fogB, fogT);

            m_pixels[static_cast<size_t>(y * SCREEN_W + col)] = pix;
        }
    }
}

// ─────────────────────────────────────────────────────
// Sprite Rendering (enemies + pickups, z-buffer sorted)
// ─────────────────────────────────────────────────────
void Renderer::renderSprites(const Player& p,
                              const std::vector<Enemy>& enemies,
                              const std::vector<Pickup>& pickups,
                              AssetManager& assets) {
    std::vector<SpriteEntry> sprites;
    sprites.reserve(enemies.size() + pickups.size());

    // Enemies
    for (const auto& e : enemies) {
        if (e.isDead()) continue;
        SDL_Texture* tex = assets.getTexture(e.spriteKey());
        if (!tex) continue;
        double dx = e.pos.x - p.posX;
        double dy = e.pos.y - p.posY;
        int tw = 64, th = 64;
        SDL_QueryTexture(tex, nullptr, nullptr, &tw, &th);
        sprites.push_back({dx*dx + dy*dy, e.pos.x, e.pos.y, tex, tw, th, 1.0});
    }

    // Pickups
    for (const auto& pk : pickups) {
        if (pk.collected) continue;
        SDL_Texture* tex = assets.getTexture(pk.spriteKey());
        if (!tex) continue;
        double dx = pk.pos.x - p.posX;
        double dy = pk.pos.y - p.posY;
        int tw = 32, th = 32;
        SDL_QueryTexture(tex, nullptr, nullptr, &tw, &th);
        sprites.push_back({dx*dx + dy*dy, pk.pos.x, pk.pos.y, tex, tw, th, 0.6});
    }

    // Sort far-to-near
    std::sort(sprites.begin(), sprites.end(),
        [](const SpriteEntry& a, const SpriteEntry& b) { return a.distSq > b.distSq; });

    // Camera inverse determinant
    double invDet = 1.0 / (p.planeX * p.dirY - p.dirX * p.planeY);

    for (const auto& sp : sprites) {
        double sprX = sp.worldX - p.posX;
        double sprY = sp.worldY - p.posY;

        // Transform into camera space
        double transformX =  invDet * (p.dirY  * sprX - p.dirX  * sprY);
        double transformY =  invDet * (-p.planeY * sprX + p.planeX * sprY);

        if (transformY <= 0.1) continue;  // behind or too close

        int sprScreenX = static_cast<int>((SCREEN_W / 2) * (1.0 + transformX / transformY));

        int sprH = std::abs(static_cast<int>(SCREEN_H / transformY * sp.scale));
        int sprW = sprH;

        int drawStartY = std::max(0, SCREEN_H / 2 - sprH / 2);
        int drawEndY   = std::min(SCREEN_H - 1, SCREEN_H / 2 + sprH / 2);
        int drawStartX = std::max(0, sprScreenX - sprW / 2);
        int drawEndX   = std::min(SCREEN_W - 1, sprScreenX + sprW / 2);

        if (sprW <= 0 || sprH <= 0) continue;

        double fogT = clampd((transformY - 2.0) / 12.0, 0.0, 1.0);

        int tw = sp.texW, th = sp.texH;
        const uint32_t* texPix = getTexPixels(sp.tex, tw, th);

        for (int sx = drawStartX; sx <= drawEndX; ++sx) {
            if (transformY >= m_zBuf[static_cast<size_t>(sx)]) continue;  // occluded

            int texX = (sx - (sprScreenX - sprW / 2)) * tw / sprW;
            texX = std::max(0, std::min(tw - 1, texX));

            for (int sy = drawStartY; sy <= drawEndY; ++sy) {
                int texY = (sy - drawStartY) * th / sprH;
                texY = std::max(0, std::min(th - 1, texY));

                uint32_t pix = texPix[static_cast<size_t>(texY * tw + texX)];
                uint8_t a = static_cast<uint8_t>((pix >> 24) & 0xFF);
                if (a < 128) continue;  // transparent

                pix = applyFog(pix, Palette::VICE_PURPLE.r, Palette::VICE_PURPLE.g,
                               Palette::VICE_PURPLE.b, fogT);
                pix |= 0xFF000000u;
                m_pixels[static_cast<size_t>(sy * SCREEN_W + sx)] = pix;
            }
        }
    }
}

void Renderer::applyDamageFlash(double alpha) {
    if (alpha <= 0.0) return;
    uint8_t a = static_cast<uint8_t>(std::min(1.0, alpha) * 180.0);
    for (auto& pix : m_pixels) {
        uint8_t r, g, b, pa;
        unpackRGBA(pix, r, g, b, pa);
        r = static_cast<uint8_t>(std::min(255, r + static_cast<int>(Palette::BLOOD_RED.r * a / 255)));
        pix = packRGBA(r, g, b, pa);
    }
}

void Renderer::render(const Map& map,
                      const Player& player,
                      const std::vector<Enemy>& enemies,
                      const std::vector<Pickup>& pickups,
                      AssetManager& assets,
                      [[maybe_unused]] double screenShake,
                      double damageFlash) {
    renderFloorCeiling(player, map);
    renderWalls(player, map, assets);
    renderSprites(player, enemies, pickups, assets);
    if (damageFlash > 0.0) applyDamageFlash(damageFlash);

    // Upload pixel buffer to streaming texture
    SDL_UpdateTexture(m_screen, nullptr, m_pixels.data(), SCREEN_W * 4);
}

void Renderer::present(SDL_Renderer* sdlRenderer, double screenShake) {
    SDL_Rect dst = {0, 0, SCREEN_W, SCREEN_H};

    if (screenShake > 0.0) {
        static double shakeTime = 0.0;
        shakeTime += 0.016;
        int sx = static_cast<int>(std::sin(shakeTime * 47.0) * screenShake * 6.0);
        int sy = static_cast<int>(std::cos(shakeTime * 31.0) * screenShake * 4.0);
        dst.x += sx; dst.y += sy;
    }

    // Scale to window
    int ww = 0, wh = 0;
    SDL_GetRendererOutputSize(sdlRenderer, &ww, &wh);
    SDL_Rect fullWin = {0, 0, ww, wh};
    SDL_RenderCopy(sdlRenderer, m_screen, nullptr, &fullWin);
    (void)dst;
}

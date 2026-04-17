#pragma once
#include <vector>
#include "Utils.h"

struct Particle {
    double worldX = 0.0, worldY = 0.0;
    double velX   = 0.0, velY   = 0.0;
    double life   = 0.0;
    double maxLife= 1.0;
    Palette::Color color{255, 0, 0, 255};
    double size   = 0.05;
};

class ParticleSystem {
public:
    void spawnBloodSplat(double x, double y, int count = 10);
    void spawnExplosion (double x, double y, int count = 20);
    void spawnMuzzleFlash(double screenFlashTime = 0.06);

    void update(double dt);
    void clear();

    double muzzleFlashTimer = 0.0;

    const std::vector<Particle>& particles() const { return m_particles; }

private:
    std::vector<Particle> m_particles;
    static constexpr size_t MAX_PARTICLES = 512;
};

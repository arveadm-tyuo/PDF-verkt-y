#include "Particle.h"
#include <cmath>
#include <random>
#include <algorithm>

static std::mt19937 s_prng{1234};

void ParticleSystem::spawnBloodSplat(double x, double y, int count) {
    if (m_particles.size() >= MAX_PARTICLES) return;
    std::uniform_real_distribution<double> ang(0.0, 2.0 * PI);
    std::uniform_real_distribution<double> spd(0.5, 3.0);
    std::uniform_real_distribution<double> lif(0.3, 0.8);

    int actual = std::min(count,
        static_cast<int>(MAX_PARTICLES - m_particles.size()));
    for (int i = 0; i < actual; ++i) {
        double a = ang(s_prng);
        double s = spd(s_prng);
        double l = lif(s_prng);
        m_particles.push_back({x, y, std::cos(a)*s, std::sin(a)*s,
                               l, l, Palette::BLOOD_RED, 0.04});
    }
}

void ParticleSystem::spawnExplosion(double x, double y, int count) {
    if (m_particles.size() >= MAX_PARTICLES) return;
    std::uniform_real_distribution<double> ang(0.0, 2.0 * PI);
    std::uniform_real_distribution<double> spd(1.0, 5.0);
    std::uniform_real_distribution<double> lif(0.4, 1.0);
    std::uniform_int_distribution<int>     col(0, 1);

    int actual = std::min(count,
        static_cast<int>(MAX_PARTICLES - m_particles.size()));
    for (int i = 0; i < actual; ++i) {
        double a = ang(s_prng);
        double s = spd(s_prng);
        double l = lif(s_prng);
        Palette::Color c = col(s_prng) ? Palette::HOT_ORANGE : Palette::VICE_PINK;
        m_particles.push_back({x, y, std::cos(a)*s, std::sin(a)*s,
                               l, l, c, 0.07});
    }
}

void ParticleSystem::spawnMuzzleFlash(double screenFlashTime) {
    muzzleFlashTimer = screenFlashTime;
}

void ParticleSystem::update(double dt) {
    if (muzzleFlashTimer > 0.0) muzzleFlashTimer -= dt;

    for (auto& p : m_particles) {
        p.worldX += p.velX * dt;
        p.worldY += p.velY * dt;
        p.velX   *= 0.85;
        p.velY   *= 0.85;
        p.life   -= dt;
    }

    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(),
                       [](const Particle& p){ return p.life <= 0.0; }),
        m_particles.end());
}

void ParticleSystem::clear() {
    m_particles.clear();
    muzzleFlashTimer = 0.0;
}

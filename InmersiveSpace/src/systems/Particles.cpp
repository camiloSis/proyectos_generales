#include "systems/Particles.h"

#include <cmath>

#include "raymath.h"
#include "rlgl.h"
#include "world/SoftDot.h"

Particles::Particles(int capacity, unsigned int seed) : pool_(static_cast<std::size_t>(capacity)), dot_(loadSoftDot()), rng_(seed) {}

Particles::~Particles() {
    UnloadTexture(dot_);
}

void Particles::exhaust(Vector3 position, Vector3 velocity, float size, Color color) {
    std::uniform_real_distribution<float> spread(-1.0f, 1.0f);
    Vector3 jitter{};
    jitter.x = spread(rng_);
    jitter.y = spread(rng_);
    jitter.z = spread(rng_);
    const float life = 0.28f + 0.12f * spread(rng_);
    pool_[next_] = {position + jitter * 0.08f, velocity + jitter * 1.6f, color, size, life, life};
    next_ = (next_ + 1) % pool_.size();
}

void Particles::explode(Vector3 position, float scale, int count, Color color) {
    std::uniform_real_distribution<float> axis(-1.0f, 1.0f);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    for (int i = 0; i < count; ++i) {
        Vector3 direction{};
        direction.x = axis(rng_);
        direction.y = axis(rng_);
        direction.z = axis(rng_);
        direction = Vector3Normalize(direction);

        Particle& p = pool_[next_];
        next_ = (next_ + 1) % pool_.size();
        p.position = position + direction * (scale * 0.5f * unit(rng_));
        // Una de cada tres es una llamarada lenta; el resto, chispas rápidas.
        const bool flame = i % 3 == 0;
        p.velocity = direction * (scale * (flame ? Lerp(0.3f, 1.1f, unit(rng_)) : Lerp(1.2f, 4.5f, unit(rng_))));
        p.color = ColorLerp(color, flame ? Color{255, 110, 40, 255} : WHITE, unit(rng_) * 0.6f);
        p.size = scale * (flame ? Lerp(0.35f, 0.75f, unit(rng_)) : Lerp(0.05f, 0.13f, unit(rng_)));
        p.maxLife = flame ? Lerp(0.35f, 0.8f, unit(rng_)) : Lerp(0.6f, 1.5f, unit(rng_));
        p.life = p.maxLife;
    }
}

void Particles::update(float dt) {
    const float drag = std::exp(-1.2f * dt);
    for (Particle& p : pool_) {
        if (p.life <= 0.0f) continue;
        p.life -= dt;
        p.position += p.velocity * dt;
        p.velocity *= drag;
    }
}

void Particles::clear() {
    for (Particle& p : pool_) p.life = 0.0f;
}

void Particles::shift(Vector3 offset) {
    for (Particle& p : pool_) p.position += offset;
}

void Particles::turn(Vector3 center, Vector3 axis, float angle) {
    for (Particle& p : pool_) {
        p.position = center + Vector3RotateByAxisAngle(p.position - center, axis, angle);
        p.velocity = Vector3RotateByAxisAngle(p.velocity, axis, angle);
    }
}

void Particles::draw(const Camera3D& camera) const {
    const Vector3 forward = Vector3Normalize(camera.target - camera.position);
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, camera.up));
    const Vector3 up = Vector3CrossProduct(right, forward);

    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlSetTexture(dot_.id);
    rlBegin(RL_QUADS);
    for (const Particle& p : pool_) {
        if (p.life <= 0.0f) continue;
        const float remaining = p.life / p.maxLife;
        const Vector3 r = right * (p.size * remaining);
        const Vector3 u = up * (p.size * remaining);
        const Vector3 a = p.position - r - u, b = p.position + r - u, c = p.position + r + u,
                      d = p.position - r + u;
        rlColor4ub(p.color.r, p.color.g, p.color.b, static_cast<unsigned char>(255.0f * remaining));
        rlTexCoord2f(0.0f, 1.0f);
        rlVertex3f(a.x, a.y, a.z);
        rlTexCoord2f(1.0f, 1.0f);
        rlVertex3f(b.x, b.y, b.z);
        rlTexCoord2f(1.0f, 0.0f);
        rlVertex3f(c.x, c.y, c.z);
        rlTexCoord2f(0.0f, 0.0f);
        rlVertex3f(d.x, d.y, d.z);
    }
    rlEnd();
    rlSetTexture(0);
    EndBlendMode();
    rlEnableDepthMask();
}

#include "entities/Projectile.h"

#include "raymath.h"
#include "rlgl.h"

namespace {

constexpr float kLength = 18.0f;

void drawBeam(Vector3 head, Vector3 tail, Vector3 side, float halfWidth, Color color) {
    const Vector3 s = side * halfWidth;
    const Vector3 a = tail - s, b = tail + s, c = head + s, d = head - s;
    rlColor4ub(color.r, color.g, color.b, 0);  // la cola se desvanece
    rlVertex3f(a.x, a.y, a.z);
    rlVertex3f(b.x, b.y, b.z);
    rlColor4ub(color.r, color.g, color.b, color.a);
    rlVertex3f(c.x, c.y, c.z);
    rlVertex3f(d.x, d.y, d.z);
}

}  // namespace

ProjectilePool::ProjectilePool(int capacity) : pool_(static_cast<std::size_t>(capacity)) {}

void ProjectilePool::fire(Vector3 position, Vector3 velocity, float life) {
    pool_[next_] = {position, position, velocity, life};
    next_ = (next_ + 1) % pool_.size();
}

void ProjectilePool::update(float dt) {
    for (Projectile& p : pool_) {
        if (!p.active()) continue;
        p.life -= dt;
        p.previous = p.position;
        p.position += p.velocity * dt;
    }
}

void ProjectilePool::clear() {
    for (Projectile& p : pool_) p.life = 0.0f;
}

void ProjectilePool::shift(Vector3 offset) {
    for (Projectile& p : pool_) {
        p.position += offset;
        p.previous += offset;
    }
}

void ProjectilePool::draw(const Camera3D& camera) const {
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    rlBegin(RL_QUADS);
    for (const Projectile& p : pool_) {
        if (!p.active()) continue;
        const Vector3 direction = Vector3Normalize(p.velocity);
        const Vector3 toCamera = camera.position - p.position;
        const Vector3 side = Vector3Normalize(Vector3CrossProduct(direction, toCamera));
        const Vector3 tail = p.position - direction * kLength;
        // Se ensancha con la distancia para que siga siendo visible.
        const float width = 0.12f + Vector3Length(toCamera) * 0.0025f;
        drawBeam(p.position, tail, side, width * 2.2f, {30, 200, 90, 130});
        drawBeam(p.position, tail, side, width, {190, 255, 200, 255});
    }
    rlEnd();
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

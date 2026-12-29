#include "systems/Debris.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/GravityLens.h"
#include "world/SoftDot.h"

namespace {

constexpr float kFadeIn = 0.4f;
constexpr float kFadeOut = 4.0f;
constexpr float kMinAngularSize = 0.0016f;

}  // namespace

Debris::Debris(int capacity, unsigned int seed)
    : pool_(static_cast<std::size_t>(capacity)), dot_(loadSoftDot()), rng_(seed) {}

Debris::~Debris() {
    UnloadTexture(dot_);
}

void Debris::emit(Vector3 position, Vector3 velocity, float size, Color color) {
    pool_[next_] = {position, velocity, size, config::kDebrisLife, color};
    next_ = (next_ + 1) % pool_.size();
}

void Debris::shatter(Vector3 position, Vector3 velocity, Vector3 axis, float halfLength, float width, int count) {
    std::normal_distribution<float> spread(0.0f, 0.5f);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    for (int i = 0; i < count; ++i) {
        Vector3 jitter{};
        jitter.x = spread(rng_);
        jitter.y = spread(rng_);
        jitter.z = spread(rng_);
        const Vector3 place = position + axis * (spread(rng_) * 2.0f * halfLength) + jitter * width;
        const Color color = ColorLerp({150, 95, 60, 255}, {255, 190, 120, 255}, unit(rng_));
        emit(place, velocity + jitter * 1.5f, width * Lerp(0.12f, 0.4f, unit(rng_)), color);
    }
}

int Debris::update(float dt, const GravityField& gravity, const DiscZone& zone) {
    int swallowed = 0;
    for (Grain& grain : pool_) {
        if (grain.life <= 0.0f) continue;
        grain.life -= dt;
        if (gravity.advance(grain.position, grain.velocity, dt)) {
            grain.life = 0.0f;
            const float distance = Vector3Distance(grain.position, zone.center.position);
            swallowed += distance <= zone.center.radius * 1.01f ? 1 : 0;
            continue;
        }
        const Vector3 offset = grain.position - zone.center.position;
        const float distance = Vector3Length(offset);
        if (distance >= zone.outer || distance <= zone.center.radius) continue;
        // El roce lleva cada grano hacia la órbita circular del disco. Va algo más
        // lento que esa órbita, así que baja en espiral.
        const Vector3 along = Vector3Normalize(Vector3CrossProduct(zone.axis, offset));
        const float height = Vector3DotProduct(offset, zone.axis);
        const Vector3 orbit = along * (circularSpeed(zone.center, distance) * 0.97f) - zone.axis * (height * 1.5f);
        const float grip = config::kDiscFriction * (1.0f - distance / zone.outer);
        grain.velocity = Vector3Lerp(grain.velocity, orbit, 1.0f - std::exp(-grip * dt));
    }
    return swallowed;
}

void Debris::shift(Vector3 offset) {
    for (Grain& grain : pool_) grain.position += offset;
}

void Debris::clear() {
    for (Grain& grain : pool_) grain.life = 0.0f;
}

int Debris::active() const {
    return static_cast<int>(std::count_if(pool_.begin(), pool_.end(), [](const Grain& g) { return g.life > 0.0f; }));
}

void Debris::draw(const Camera3D& camera, const DiscZone& zone, Vector4 lens) const {
    const Vector3 eye = camera.position;
    const Vector3 forward = Vector3Normalize(camera.target - eye);
    const Vector3 hole{lens.x, lens.y, lens.z};

    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    rlSetTexture(dot_.id);
    rlBegin(RL_QUADS);
    for (const Grain& grain : pool_) {
        if (grain.life <= 0.0f || Vector3DotProduct(grain.position - eye, forward) <= 0.0f) continue;
        const float size = std::max(grain.size, Vector3Distance(grain.position, eye) * kMinAngularSize);
        // Alargado en el sentido en que se mueve. Los dos extremos pasan por el lente.
        const Vector3 trail = grain.velocity * config::kDebrisTrail;
        const Vector3 head = apparentPosition(grain.position + trail, eye, hole, lens.w);
        const Vector3 tail = apparentPosition(grain.position - trail, eye, hole, lens.w);
        const Vector3 along = Vector3Normalize(head - tail);
        const Vector3 cross = Vector3CrossProduct(along, head - eye);
        if (Vector3LengthSqr(cross) < 1e-6f) continue;
        const Vector3 side = Vector3Normalize(cross) * size;
        const Vector3 a = tail - along * size - side, b = tail - along * size + side;
        const Vector3 c = head + along * size + side, d = head + along * size - side;

        const float closeness = zone.center.radius * 3.0f / Vector3Distance(grain.position, zone.center.position);
        const float heat = std::clamp(closeness * closeness, 0.0f, 1.0f);
        const Color color = ColorLerp(grain.color, ColorLerp(zone.hot, WHITE, heat * 0.4f), heat);
        const float fade = std::min({(config::kDebrisLife - grain.life) / kFadeIn, grain.life / kFadeOut, 1.0f});
        rlColor4ub(color.r, color.g, color.b, static_cast<unsigned char>(255.0f * fade * (0.32f + 0.5f * heat)));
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
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

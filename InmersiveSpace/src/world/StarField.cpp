#include "world/StarField.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <random>

#include "raymath.h"
#include "rlgl.h"
#include "world/GravityLens.h"
#include "world/SoftDot.h"

namespace {

// Tamaño aparente mínimo (radianes): evita que las estrellas lejanas parpadeen.
constexpr float kMinAngularSize = 0.0021f;
// Fracción del alcance desde la que se desvanecen, para que no aparezcan de golpe.
constexpr float kFadeStart = 0.65f;

float wrapAround(float value, float center, float range) {
    return center + std::remainder(value - center, 2.0f * range);
}

}  // namespace

StarField::StarField(int count, float range, float baseSize, unsigned int seed) : dot_(loadSoftDot()), range_(range) {
    constexpr Color kColors[] = {
        {255, 255, 255, 255}, {200, 215, 255, 255}, {160, 190, 255, 255}, {255, 240, 210, 255}, {255, 205, 165, 255},
    };
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> coordinate(-range, range);
    std::uniform_real_distribution<float> scale(0.5f, 1.5f);
    std::uniform_real_distribution<float> brightness(0.45f, 1.0f);
    std::uniform_int_distribution<int> colorIndex(0, static_cast<int>(std::size(kColors)) - 1);

    stars_.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        Star star{};
        star.position.x = coordinate(rng);
        star.position.y = coordinate(rng);
        star.position.z = coordinate(rng);
        star.size = 1.6f * baseSize * scale(rng);  // el borde suave la hace ver más chica
        star.color = kColors[colorIndex(rng)];
        star.color.a = static_cast<unsigned char>(255.0f * brightness(rng));
        stars_.push_back(star);
    }
}

StarField::~StarField() {
    UnloadTexture(dot_);
}

void StarField::update(Vector3 center) {
    for (Star& star : stars_) {
        star.position.x = wrapAround(star.position.x, center.x, range_);
        star.position.y = wrapAround(star.position.y, center.y, range_);
        star.position.z = wrapAround(star.position.z, center.z, range_);
    }
}

void StarField::shift(Vector3 offset) {
    for (Star& star : stars_) star.position += offset;
}

void StarField::draw(const Camera3D& camera, Vector3 streak, float opacity, Vector4 lens) const {
    if (opacity <= 0.0f) return;
    const Vector3 forward = Vector3Normalize(camera.target - camera.position);
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, camera.up));
    const Vector3 up = Vector3CrossProduct(right, forward);

    const bool stretched = Vector3LengthSqr(streak) > 0.01f;

    rlDrawRenderBatchActive();
    rlDisableDepthMask();  // son luz: no deben tapar nada
    if (stretched) rlDisableBackfaceCulling();
    rlSetTexture(dot_.id);
    rlBegin(RL_QUADS);
    for (const Star& star : stars_) {
        const Vector3 position = lens.w > 0.0f
                                     ? apparentPosition(star.position, camera.position, {lens.x, lens.y, lens.z}, lens.w)
                                     : star.position;
        const Vector3 offset = position - camera.position;
        if (Vector3DotProduct(offset, forward) <= 0.0f) continue;
        const float distance = Vector3Length(offset);
        const float fade = std::min((1.0f - distance / range_) / (1.0f - kFadeStart), 1.0f);
        if (fade <= 0.0f) continue;

        const float half = std::max(star.size, distance * kMinAngularSize);
        Vector3 r = right * half;
        const Vector3 u = up * half;
        Vector3 a = position - r - u;
        Vector3 b = position + r - u;
        Vector3 c = position + r + u;
        Vector3 d = position - r + u;
        if (stretched) {
            r = Vector3Normalize(Vector3CrossProduct(streak, offset)) * half;
            a = position - r;
            b = position + r;
            c = position + streak + r;
            d = position + streak - r;
        }
        rlColor4ub(star.color.r, star.color.g, star.color.b,
                   static_cast<unsigned char>(static_cast<float>(star.color.a) * fade * opacity));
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
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

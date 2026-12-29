#include "world/Planet.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"

namespace {

constexpr float kFadeStart = 0.75f;     // fracción del alcance donde empieza a desvanecerse
constexpr float kSafeStart = 500.0f;    // espacio libre alrededor del punto de partida
constexpr float kMinSeparation = 300.0f;
constexpr int kPlacementTries = 30;
constexpr int kSurfaces = 7;  // las generales; no las del sistema solar

}  // namespace

Quaternion rotationOf(float tilt, float spin) {
    return QuaternionMultiply(QuaternionFromAxisAngle({0.0f, 0.0f, 1.0f}, tilt),
                              QuaternionFromAxisAngle({0.0f, 1.0f, 0.0f}, spin));
}

PlanetField::PlanetField(int count, float range, unsigned int seed, Vector3 sunDirection)
    : rng_(seed), sunDirection_(Vector3Normalize(sunDirection)), range_(range) {
    std::uniform_real_distribution<float> coordinate(-range, range);
    planets_.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        Planet planet;
        randomizeLook(planet);
        for (int attempt = 0; attempt < kPlacementTries; ++attempt) {
            planet.position.x = coordinate(rng_);
            planet.position.y = coordinate(rng_);
            planet.position.z = coordinate(rng_);
            if (Vector3Length(planet.position) > planet.radius + kSafeStart && isFree(planet)) {
                planets_.push_back(planet);
                break;
            }
        }
    }
}

void PlanetField::randomizeLook(Planet& planet) {
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    // Al cuadrado: abundan los pequeños y los gigantes son raros.
    const float size = unit(rng_);
    planet.radius = Lerp(config::kPlanetMinRadius, config::kPlanetMaxRadius, size * size);
    planet.tilt = Lerp(-0.6f, 0.6f, unit(rng_));
    planet.spin = unit(rng_) * 2.0f * PI;
    planet.spinSpeed = Lerp(0.01f, 0.05f, unit(rng_));
    planet.surface = static_cast<Surface>(std::uniform_int_distribution<int>(0, kSurfaces - 1)(rng_));
}

bool PlanetField::isFree(const Planet& candidate) const {
    return std::none_of(planets_.begin(), planets_.end(), [&](const Planet& other) {
        return &other != &candidate && Vector3Distance(other.position, candidate.position) <
                                           other.radius + candidate.radius + kMinSeparation;
    });
}

void PlanetField::update(Vector3 center, float dt) {
    std::uniform_real_distribution<float> lateral(-range_, range_);
    for (Planet& planet : planets_) {
        planet.spin = std::remainder(planet.spin + planet.spinSpeed * dt, 2.0f * PI);

        const Vector3 offset = planet.position - center;
        const Vector3 wrapped{std::remainder(offset.x, 2.0f * range_), std::remainder(offset.y, 2.0f * range_),
                              std::remainder(offset.z, 2.0f * range_)};
        const bool crossedX = std::fabs(offset.x) > range_;
        const bool crossedY = std::fabs(offset.y) > range_;
        const bool crossedZ = std::fabs(offset.z) > range_;
        if (!crossedX && !crossedY && !crossedZ) continue;

        // Entra por la cara opuesta del cubo, que siempre queda fuera de la vista.
        randomizeLook(planet);
        for (int attempt = 0; attempt < kPlacementTries; ++attempt) {
            planet.position.x = center.x + (crossedX ? wrapped.x : lateral(rng_));
            planet.position.y = center.y + (crossedY ? wrapped.y : lateral(rng_));
            planet.position.z = center.z + (crossedZ ? wrapped.z : lateral(rng_));
            if (isFree(planet)) break;
        }
    }
}

void PlanetField::shift(Vector3 offset) {
    for (Planet& planet : planets_) planet.position += offset;
}

void PlanetField::draw(const Camera3D& camera, const BodyPainter& painter) const {
    const Vector3 forward = Vector3Normalize(camera.target - camera.position);
    const auto opacity = [&](const Planet& planet) {
        const Vector3 offset = planet.position - camera.position;
        if (Vector3DotProduct(offset, forward) < -planet.radius) return 0.0f;
        return std::clamp((1.0f - Vector3Length(offset) / range_) / (1.0f - kFadeStart), 0.0f, 1.0f);
    };
    for (const Planet& planet : planets_) {
        if (opacity(planet) <= 0.0f) continue;
        painter.planet(planet.position, planet.radius, rotationOf(planet.tilt, planet.spin), planet.surface,
                       sunDirection_, opacity(planet));
    }
    for (const Planet& planet : planets_) {
        if (opacity(planet) <= 0.0f) continue;
        painter.atmosphere(planet.position, planet.radius, planet.surface, sunDirection_, opacity(planet));
    }
}

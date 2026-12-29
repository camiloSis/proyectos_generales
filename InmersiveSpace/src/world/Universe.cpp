#include "world/Universe.h"

#include "core/Config.h"
#include "raymath.h"

namespace {

constexpr SkyPalette kHomeSky{{28.0f, 48.0f, 105.0f}, {105.0f, 30.0f, 88.0f}, {42.0f, 38.0f, 52.0f}};
constexpr SkyPalette kOtherSky{{18.0f, 120.0f, 112.0f}, {165.0f, 96.0f, 26.0f}, {70.0f, 58.0f, 34.0f}};

}  // namespace

Universe::Universe(unsigned int seed)
    : skybox_(seed, config::kSunDirection, kHomeSky),
      galaxies_(config::kGalaxies, config::kGalaxyRange, seed + 1),
      planets_(config::kPlanets, config::kPlanetRange, seed + 2, config::kSunDirection),
      farStars_(config::kFarStars, config::kFarStarRange, 0.6f, seed + 3),
      nearStars_(config::kNearStars, config::kNearStarRange, 0.12f, seed + 4),
      otherSky_(seed + 40, config::kSunDirection, kOtherSky) {}

void Universe::update(Vector3 shipPosition, Vector3 displacement, float dt, bool deepSpace) {
    galaxies_.update(displacement * config::kGalaxyParallax);
    if (deepSpace) planets_.update(shipPosition, dt);
    farStars_.update(shipPosition);
    nearStars_.update(shipPosition);
}

void Universe::rushStars(Vector3 shipPosition, Vector3 displacement) {
    farStars_.shift(displacement);
    nearStars_.shift(displacement);
    farStars_.update(shipPosition);
    nearStars_.update(shipPosition);
}

void Universe::shift(Vector3 offset, bool deepSpace) {
    // El skybox y las galaxias ya son relativos a la nave.
    if (deepSpace) planets_.shift(offset);
    farStars_.shift(offset);
    nearStars_.shift(offset);
}

void Universe::drawBackground(const Camera3D& camera, const BodyPainter& painter, bool deepSpace,
                              float skyBrightness) const {
    skybox_.draw(camera, deepSpace, skyBrightness);
    if (skyBrightness > 0.5f) galaxies_.draw(camera);
    if (deepSpace) planets_.draw(camera, painter);
}

void Universe::captureSky(Vector3 eye, bool bothSides) {
    if (!lens_.ready()) return;
    const auto paint = [this](const Skybox& sky) {
        return [this, &sky](const Camera3D& camera) {
            sky.draw(camera, false, 1.0f);
            galaxies_.draw(camera);
            farStars_.draw(camera, {}, 1.0f, {});
        };
    };
    here_.capture(eye, QuaternionIdentity(), paint(skybox_));
    // Girado, para que no se reconozcan las mismas galaxias y estrellas.
    if (bothSides) there_.capture(eye, QuaternionFromAxisAngle({0.48f, 0.6f, 0.64f}, 2.4f), paint(otherSky_));
}

void Universe::drawLensed(const Camera3D& camera, const LensScene& scene, float time) const {
    lens_.draw(camera, scene, here_.texture(), there_.texture(), time);
}

void Universe::drawStars(const Camera3D& camera, Vector3 direction, float stretch, bool lensed, Vector4 lens) const {
    const float farOpacity = lensed ? Clamp((stretch - 0.12f) * 3.0f, 0.0f, 1.0f) : 1.0f;
    farStars_.draw(camera, direction * (stretch * config::kFarStarStreak), farOpacity, lens);
    nearStars_.draw(camera, direction * (stretch * config::kNearStarStreak), 1.0f, lens);
}

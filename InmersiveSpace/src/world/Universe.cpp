#include "world/Universe.h"

#include <algorithm>

#include "core/Config.h"
#include "raymath.h"
#include "world/SkyPair.h"

Universe::Universe(unsigned int seed)
    : sky_(loadSky(config::kSkyPanorama, false)),
      galaxies_(config::kGalaxies, config::kGalaxyRange, seed + 1),
      planets_(config::kPlanets, config::kPlanetRange, seed + 2, config::kSunDirection),
      farStars_(config::kFarStars, config::kFarStarRange, 0.6f, seed + 3),
      nearStars_(config::kNearStars, config::kNearStarRange, 0.12f, seed + 4) {}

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
    const Skybox& sky = currentSky();
    sky.draw(camera, deepSpace, skyBrightness);
    photos_.draw(camera, std::max(skyBrightness, 0.6f));
    if (skyBrightness > 0.5f && !sky.photo()) galaxies_.draw(camera);
    if (deepSpace) planets_.draw(camera, painter);
}

void Universe::capture(SkyCapture& target, const Skybox& sky, Vector3 eye, Quaternion rotation) {
    target.capture(eye, rotation, [&](const Camera3D& camera) {
        sky.draw(camera, false, 1.0f);
        photos_.draw(camera, 1.0f);
        if (sky.photo()) return;
        galaxies_.draw(camera);
        farStars_.draw(camera, {}, 1.0f, {});
    });
}

void Universe::prepareSky(const SceneSpec& scene, Vector3 eye, const LensScene& lens) {
    ownSky_.reset();
    photos_.load(scene.sky.photos);
    const bool lensed = lens.active && lens_.ready();
    if (lensed && lens.wormhole) {
        const SkyPair skies(scene.panoramas);
        capture(here_, skies.home(), eye, QuaternionIdentity());
        // Girado, para que no se reconozcan las mismas galaxias y estrellas.
        const Quaternion turn = skies.other().photo() ? QuaternionIdentity() : QuaternionFromAxisAngle({0.48f, 0.6f, 0.64f}, 2.4f);
        capture(there_, skies.other(), eye, turn);
        photos_.clear();
        return;
    }
    if (!scene.panoramas.home.empty()) ownSky_ = loadSky(scene.panoramas.home, false);
    const Vector3 view = scene.sky.view * DEG2RAD;
    const Quaternion turn = QuaternionMultiply(QuaternionFromAxisAngle({0.0f, 1.0f, 0.0f}, -view.x),
                                               QuaternionMultiply(QuaternionFromAxisAngle({1.0f, 0.0f, 0.0f}, view.y),
                                                                  QuaternionFromAxisAngle({0.0f, 0.0f, 1.0f}, view.z)));
    (ownSky_ ? *ownSky_ : *sky_).setLook(turn, scene.sky.tint);
    if (!lensed) return;
    capture(here_, currentSky(), eye, QuaternionIdentity());
    // Queda la captura.
    ownSky_.reset();
    photos_.clear();
}

void Universe::drawLensed(const Camera3D& camera, const LensScene& scene, float time) const {
    lens_.draw(camera, scene, here_.texture(), there_.texture(), time);
}

void Universe::drawStars(const Camera3D& camera, Vector3 direction, float stretch, bool lensed, Vector4 lens,
                         float opacity) const {
    const float farOpacity = lensed ? Clamp((stretch - 0.12f) * 3.0f, 0.0f, 1.0f) : 1.0f;
    farStars_.draw(camera, direction * (stretch * config::kFarStarStreak), farOpacity * opacity, lens);
    nearStars_.draw(camera, direction * (stretch * config::kNearStarStreak), opacity, lens);
}

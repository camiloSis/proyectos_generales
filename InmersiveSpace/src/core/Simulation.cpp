#include "core/Simulation.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"
#include "systems/Collision.h"
#include "systems/Tide.h"

namespace {

constexpr Vector3 kGunOffset{2.68f, -0.25f, -0.7f};
constexpr Color kFire{255, 150, 60, 255};
constexpr Color kSpark{255, 220, 150, 255};

}  // namespace

Simulation::Simulation(unsigned int seed)
    : painter_(seed + 2),
      universe_(seed),
      gravity_(config::kPlanets + 32),
      asteroids_(config::kAsteroids, config::kAsteroidRange, seed + 5, config::kSunDirection,
                 universe_.planets().planets()),
      debris_(config::kMaxDebris, seed + 7),
      projectiles_(config::kMaxProjectiles),
      particles_(config::kMaxParticles, seed + 6),
      seed_(seed),
      hull_(config::kMaxHull) {
    contacts_.reserve(static_cast<std::size_t>(config::kAsteroids + config::kPlanets) + 32);
    sounds_.reserve(64);
    path_.reserve(static_cast<std::size_t>(config::kPathPoints));
    updateGravity();
    camera_.snap(ship_);
}

void Simulation::arrive(const Destination& destination) {
    if (scene_.isFree()) deepSpaceShip_ = ship_;
    holeFlight_.reset();
    projectiles_.clear();
    debris_.clear();
    stretch_ = 1.0f;
    particles_.clear();
    scene_.build(destination, seed_);
    if (scene_.isFree()) {
        ship_.place(deepSpaceShip_.position(), deepSpaceShip_.yaw(), deepSpaceShip_.pitch());
        camera_.snap(ship_);
        asteroids_.leaveOrbits();
    } else {
        placeAtArrival();
        asteroids_.enterOrbits(scene_.asteroidZone());
    }
    universe_.prepareSky(destination.scene, ship_.position(), scene_.lens());
    updateGravity();
    predictPath();
    message_.clear();
    hull_ = config::kMaxHull;
    updateRadar();
}

void Simulation::placeAtArrival() {
    // Un poco por encima del plano, mirando al objeto.
    constexpr float kElevation = 0.3f;
    const float distance = scene_.arrivalDistance();
    const Vector3 offset{0.0f, distance * std::sin(kElevation), distance * std::cos(kElevation)};
    ship_.place(scene_.center() + offset, 0.0f, -kElevation);
    camera_.snap(ship_);
    relocated_ = true;
    holeFlight_.reset();
}

void Simulation::say(const char* text) {
    message_ = text;
    messageTime_ = config::kMessageTime;
}

void Simulation::updateTravel(float warp, float dt) {
    warp_ = warp;
    time_ += dt;
    camera_.widen(warp * config::kTravelFov);
    universe_.rushStars(ship_.position(), ship_.forward() * (-warp * config::kTravelStarSpeed * dt));
    scene_.update(dt);
    updateGravity();
    updateAsteroids(dt);
    particles_.update(dt);
}

Vector3 Simulation::aimPoint() const {
    return ship_.position() + ship_.forward() * config::kAimDistance;
}

void Simulation::update(const InputState& input, float dt) {
    time_ += dt;
    relocated_ = false;
    const Vector3 before = ship_.position();
    landedTime_ += dt;
    if (scene_.hasHorizon()) {
        const float radius = scene_.bodies().front().radius;
        holeFlight_.steer(ship_, input, gravity_, scene_.center(), radius, dt);
        if (holeFlight_.active()) report(holeFlight_.settle(ship_, before, scene_.center(), radius, dt));
    } else {
        ship_.update(input, gravity_, dt);
    }
    scene_.update(dt);
    collideShip(before);
    if (!relocated_) collideScene(before);
    if (!relocated_) feelTide(dt);
    const Vector3 displacement = relocated_ ? Vector3{} : ship_.position() - before;
    distance_ += static_cast<double>(Vector3Length(displacement));

    universe_.update(ship_.position(), displacement, dt, scene_.isFree());
    updateGravity();
    updateAsteroids(dt);
    projectiles_.update(dt);
    collideProjectiles();
    fireWeapons(input, dt);
    emitExhaust(dt);
    particles_.update(dt);
    repairDelay_ -= dt;
    if (repairDelay_ <= 0.0f) hull_ = std::min(hull_ + config::kHullRepairRate * dt, config::kMaxHull);
    messageTime_ -= dt;
    if (messageTime_ <= 0.0f) message_.clear();
    crashFlash_ = std::max(crashFlash_ - dt * 2.0f, 0.0f);
    veil_ = relocated_ ? 1.0f : std::max(veil_ - dt * 1.2f, 0.0f);

    recenterOrigin();
    updateGravity();
    predictPath();
    warp_ = ship_.turbo() * config::kTurboStreak;
    const float fov = HoleFlight::widening(holeDistance(), ship_.turbo());
    fov_ += (fov - fov_) * (1.0f - std::exp(-config::kFovResponse * dt));
    camera_.widen(fov_);
    camera_.update(ship_, dt);  // al final: usa la posición ya recentrada
    updateRadar();
}

void Simulation::updateGravity() {
    gravity_.clear();
    if (scene_.isFree()) {
        for (const Planet& planet : universe_.planets().planets()) {
            gravity_.add({planet.position, planet.radius, config::kPlanetGravity * planet.radius * planet.radius, false,
                          planet.radius * config::kPlanetReach});
        }
    } else {
        scene_.addGravity(gravity_);
    }
    pull_ = holeFlight_.active() ? Pull{} : gravity_.pullAt(ship_.position());
}

void Simulation::updateAsteroids(float dt) {
    asteroids_.update(ship_.position(), dt, universe_.planets().planets(), gravity_);
    scene_.shedGas(debris_, dt);
    const DiscZone disc = scene_.discZone();
    const int swallowed = debris_.update(dt, gravity_, disc);
    if (swallowed > 0) scene_.feed(static_cast<float>(swallowed) * 0.002f);
    for (Asteroid& asteroid : asteroids_.all()) {
        if (disc.outer > 0.0f && !asteroid.fallen &&
            Vector3Distance(asteroid.position, disc.center.position) < scene_.rockTideRadius()) {
            tearAsteroid(asteroid);
            continue;
        }
        if (!asteroid.fallen) continue;
        // En un agujero negro desaparece sin más: no hay superficie contra la que estallar.
        const bool hole = scene_.type() == SceneType::BlackHole || scene_.type() == SceneType::Quasar;
        if (hole) {
            asteroids_.respawn(asteroid, ship_.position(), universe_.planets().planets());
        } else {
            destroyAsteroid(asteroid);
        }
    }
}

void Simulation::tearAsteroid(Asteroid& asteroid) {
    const Vector3 inward = Vector3Normalize(scene_.center() - asteroid.position);
    const float longer = tide::stretch(1.0f, config::kRockSoftness, config::kMaxStretch);
    debris_.shatter(asteroid.position, asteroid.velocity, inward, asteroid.radius * longer, asteroid.radius,
                    config::kDebrisPerRock);
    scene_.feed(0.5f);
    sound(SoundCue::Explosion, asteroid.position, 0.5f);
    asteroids_.respawn(asteroid, ship_.position(), universe_.planets().planets());
}

void Simulation::feelTide(float dt) {
    stretch_ = 1.0f;
    const float reach = scene_.shipTideRadius();
    if (reach <= 0.0f) {
        // En los supermasivos la marea solo importa junto al centro; aquí es un efecto visual.
        stretch_ = HoleFlight::stretch(holeDistance());
        return;
    }
    const float closeness = reach / std::max(Vector3Distance(ship_.position(), scene_.center()), 1.0f);
    stretch_ = tide::stretch(closeness, config::kShipSoftness, config::kMaxStretch);
    if (closeness < 1.0f) return;
    camera_.shake(dt * 2.0f);
    // La marea crece con el cubo; al cuadrado, para que ninguna caída veloz la esquive.
    const float tidalPull = closeness * closeness * closeness;
    damage(config::kTideDamage * tidalPull * tidalPull * dt,
           "La marea despedazó la nave: aquí la gravedad tira mucho más de un extremo que del otro.");
}

void Simulation::predictPath() {
    path_.clear();
    if (ship_.mode() != FlightMode::FreeFall) return;
    Vector3 position = ship_.position();
    Vector3 velocity = ship_.velocity();
    for (int i = 0; i < config::kPathPoints; ++i) {
        const bool hit = gravity_.advance(position, velocity, config::kPathTime / static_cast<float>(config::kPathPoints));
        path_.push_back(position);
        if (hit) break;
    }
}

void Simulation::drawPath() const {
    if (path_.size() < 2) return;
    painter_.beginBeams();
    for (std::size_t i = 1; i < path_.size(); i += 2) {  // a trazos
        const float left = 1.0f - static_cast<float>(i) / static_cast<float>(config::kPathPoints);
        painter_.line(path_[i - 1], path_[i], 0.12f, Fade({120, 230, 255, 255}, 0.25f + 0.75f * left));
    }
    painter_.endBeams();
}

void Simulation::sound(SoundCue cue, Vector3 position, float volume) {
    const float distance = Vector3Distance(position, ship_.position());
    if (sounds_.size() < sounds_.capacity()) sounds_.push_back({cue, volume / (1.0f + distance / config::kHearingDistance)});
}

void Simulation::damage(float amount, const char* lossMessage) {
    hull_ -= amount;
    repairDelay_ = config::kHullRepairDelay;
    if (hull_ > 0.0f) return;
    hull_ = config::kMaxHull;
    particles_.explode(ship_.position(), 8.0f, 80, kFire);
    if (!scene_.isFree()) placeAtArrival();
    say(lossMessage);
}

void Simulation::emitExhaust(float dt) {
    const float power = Clamp(ship_.speed() / config::kCruiseSpeed, 0.0f, 1.0f);
    exhaust_ += config::kExhaustPerSecond * power * dt;
    const Color color = ColorLerp({255, 130, 50, 150}, {100, 160, 255, 170}, ship_.turbo());
    // Se quedan un poco atrás respecto a la nave, sin perderla de vista.
    const Vector3 velocity = ship_.velocity() - ship_.forward() * (14.0f + 26.0f * ship_.turbo());
    for (; exhaust_ >= 1.0f; exhaust_ -= 1.0f) {
        for (int i = 0; i < 2; ++i) particles_.exhaust(ship_.enginePosition(i), velocity, 0.28f, color);
    }
}

float Simulation::radarRange() const {
    return scene_.isFree() ? config::kPlanetRange : scene_.arrivalDistance() * 2.0f;
}

void Simulation::updateRadar() {
    contacts_.clear();
    for (const Body& body : scene_.bodies()) {
        const Color color = body.look == Look::BlackHole ? Color{255, 120, 90, 255}
                            : body.look == Look::Planet  ? Color{120, 200, 255, 255}
                                                         : body.color;
        contacts_.push_back({scene_.worldPosition(body), body.look == Look::Planet ? 3.0f : 5.0f, color});
    }
    const float asteroidRadar = scene_.isFree() ? 350.0f : radarRange();
    for (const Asteroid& asteroid : asteroids_.all()) {
        if (Vector3Distance(asteroid.position, ship_.position()) > asteroidRadar) continue;
        contacts_.push_back({asteroid.position, 1.6f, {190, 175, 155, 255}});
    }
    if (!scene_.isFree()) return;
    for (const Planet& planet : universe_.planets().planets()) {
        if (Vector3Distance(planet.position, ship_.position()) > config::kPlanetRange) continue;
        contacts_.push_back({planet.position, 4.0f, {120, 200, 255, 255}});
    }
}

Vector3 Simulation::lightDirection() const {
    // En un destino, la luz viene de su objeto central.
    const Vector3 toCenter = scene_.center() - ship_.position();
    if (scene_.isFree() || Vector3Length(toCenter) < 1.0f) return Vector3Normalize(config::kSunDirection);
    // Se levanta y se acerca a la cámara: a contraluz puro la nave sería una silueta.
    return Vector3Normalize(Vector3Normalize(toCenter) + Vector3{0.0f, 1.3f, 0.0f} - ship_.forward() * 0.9f);
}

void Simulation::fireWeapons(const InputState& input, float dt) {
    fireCooldown_ = std::max(fireCooldown_ - dt, 0.0f);
    if (!input.fire || fireCooldown_ > 0.0f) return;
    fireCooldown_ = config::kFireInterval;

    Vector3 gun = kGunOffset;
    if (leftGun_) gun.x = -gun.x;
    leftGun_ = !leftGun_;
    const Vector3 muzzle = ship_.position() + Vector3RotateByQuaternion(gun, ship_.orientation());
    const Vector3 direction = Vector3Normalize(aimPoint() - muzzle);
    sound(SoundCue::Shot, muzzle, 0.45f);
    projectiles_.fire(muzzle, direction * (config::kProjectileSpeed + ship_.speed()), config::kProjectileLife);
}

void Simulation::crash(Vector3 normal, float push) {
    const float speed = std::min(Vector3Length(ship_.velocity()), config::kTurboSpeed);
    sound(SoundCue::Crash, ship_.position(), 0.5f + 0.4f * ship_.turbo());
    camera_.shake(0.45f + 0.5f * ship_.turbo());
    ship_.bounce(normal, push);
    crashFlash_ = 1.0f;
    ++crashes_;
    damage(config::kCrashDamage + config::kCrashDamagePerSpeed * speed,
           "Blindaje agotado: la nave se reparó en un lugar seguro.");
}

void Simulation::hitSolid(Vector3 center, float radius, bool landable) {
    const float reach = radius + config::kShipRadius;
    const Vector3 offset = ship_.position() - center;
    if (Vector3Length(offset) >= reach) return;
    const Vector3 normal = Vector3Normalize(offset);
    ship_.shift(center + normal * reach - ship_.position());  // la devuelve a la superficie
    const float impact = -Vector3DotProduct(ship_.velocity(), normal);
    if (landable && impact < config::kLandingSpeed) {
        ship_.land(normal);
        if (landedTime_ > 2.0f) say("Aterrizaste. Acelera hacia el cielo para despegar.");
        landedTime_ = 0.0f;
        return;
    }
    particles_.explode(ship_.position() - normal * config::kShipRadius, 4.0f, 30, kSpark);
    crash(normal, landable ? config::kSurfaceKnockSpeed : config::kKnockSpeed + ship_.speed() * 0.4f);
}

void Simulation::collideScene(Vector3 before) {
    const std::vector<Body>& bodies = scene_.bodies();
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        const Vector3 center = scene_.worldPosition(bodies[i]);
        if (bodies[i].look != Look::BlackHole && bodies[i].look != Look::Wormhole) {
            hitSolid(center, bodies[i].radius, bodies[i].look == Look::Planet);
            if (relocated_) return;
            continue;
        }
        if (bodies[i].look == Look::BlackHole && holeFlight_.active()) continue;
        if (collision::sweepSphere(before, ship_.position(), center, bodies[i].radius) < 0.0f) continue;

        crashFlash_ = 0.0f;
        if (bodies[i].look == Look::BlackHole) {
            report(holeFlight_.enter(ship_, center, bodies[i].radius));
        } else {
            // Lo que avanzó más allá de la garganta queda del otro lado. En estas
            // coordenadas el rumbo no cambia: la nave sigue de largo.
            const Vector3 offset = ship_.position() - center;
            const float distance = Vector3Length(offset);
            if (distance <= 0.0f || distance >= bodies[i].radius) return;
            const Vector3 normal = offset / distance;
            ship_.shift(center - normal * (2.0f * bodies[i].radius - distance) - ship_.position());
            scene_.crossWormhole(normal);
            sound(SoundCue::Portal, ship_.position(), 0.9f);
            say("Atravesaste el agujero de gusano: este es el otro lado.");
        }
        return;
    }
}

float Simulation::holeDistance() const {
    if (!scene_.hasHorizon()) return 1.0e6f;
    return Vector3Distance(ship_.position(), scene_.center()) / scene_.bodies().front().radius;
}

void Simulation::report(HoleFlight::Event event) {
    if (event == HoleFlight::Event::None) return;
    if (event != HoleFlight::Event::GravityBack) sound(SoundCue::Portal, ship_.position(), 0.9f);
    say(HoleFlight::message(event));
}

void Simulation::collideShip(Vector3 before) {
    if (scene_.isFree()) {
        for (const Planet& planet : universe_.planets().planets()) hitSolid(planet.position, planet.radius, true);
    }
    for (Asteroid& asteroid : asteroids_.all()) {
        const float reach = asteroid.radius + config::kShipRadius;
        if (collision::sweepSphere(before, ship_.position(), asteroid.position, reach) < 0.0f) continue;
        const Vector3 normal = Vector3Normalize(before - asteroid.position);
        destroyAsteroid(asteroid);
        crash(normal, config::kKnockSpeed + ship_.speed() * 0.4f);
        if (relocated_) return;  // 'before' ya no sirve para barrer el recorrido
    }
}

void Simulation::collideProjectiles() {
    for (Projectile& shot : projectiles_.all()) {
        if (!shot.active()) continue;

        // Solo cuenta lo primero que toca en su recorrido.
        float nearest = 2.0f;
        Asteroid* target = nullptr;
        const auto block = [&](Vector3 center, float radius) {
            const float t = collision::sweepSphere(shot.previous, shot.position, center, radius);
            if (t < 0.0f || t >= nearest) return;
            nearest = t;
            target = nullptr;
        };
        for (const Body& body : scene_.bodies()) {
            if (body.look == Look::BlackHole && insideHorizon()) continue;
            block(scene_.worldPosition(body), body.radius);
        }
        for (Asteroid& asteroid : asteroids_.all()) {
            const float t = collision::sweepSphere(shot.previous, shot.position, asteroid.position, asteroid.radius);
            if (t < 0.0f || t >= nearest) continue;
            nearest = t;
            target = &asteroid;
        }
        if (scene_.isFree()) {
            for (const Planet& planet : universe_.planets().planets()) block(planet.position, planet.radius);
        }
        if (nearest > 1.0f) continue;

        shot.life = 0.0f;
        particles_.explode(Vector3Lerp(shot.previous, shot.position, nearest), 2.5f, 10, kSpark);
        if (target != nullptr && --target->health <= 0) {
            destroyAsteroid(*target);
            ++destroyed_;
        }
    }
}

void Simulation::destroyAsteroid(Asteroid& asteroid) {
    if (Vector3Distance(asteroid.position, ship_.position()) < config::kAsteroidRange) {
        particles_.explode(asteroid.position, asteroid.radius, 90, kFire);
        sound(SoundCue::Explosion, asteroid.position, 0.9f);
    }
    asteroids_.respawn(asteroid, ship_.position(), universe_.planets().planets());
}

void Simulation::recenterOrigin() {
    // Lejos del origen los float pierden precisión y la imagen tiembla.
    if (Vector3Length(ship_.position()) < config::kOriginShiftDistance) return;
    const Vector3 offset = Vector3Negate(ship_.position());
    ship_.shift(offset);
    // Lo del espacio profundo se queda quieto mientras se visita un destino.
    universe_.shift(offset, scene_.isFree());
    scene_.shift(offset);
    asteroids_.shift(offset);
    projectiles_.shift(offset);
    debris_.shift(offset);
    particles_.shift(offset);
}

void Simulation::draw() {
    const Camera3D& view = camera_.view();
    BeginMode3D(view);
    // Con el fondo más oscuro resaltan los objetos tenues.
    const bool faint = scene_.type() == SceneType::Galaxy || scene_.type() == SceneType::Nebula;
    painter_.begin(view, time_);
    LensScene lens = scene_.lens();
    lens.eye = lens.wormhole ? wormholeEye(ship_.position(), view.position, lens.center, lens.radius)
                             : HoleFlight::eye(ship_.position(), view.position, holeDistance());
    const float eyeDistance = scene_.hasHorizon() ? Vector3Distance(lens.eye, lens.center) / lens.radius : 1.0e6f;
    const bool lensed = lens.active && universe_.canLens();
    const Vector4 bend{lens.center.x, lens.center.y, lens.center.z, lensed && !lens.wormhole ? lens.radius : 0.0f};
    if (lensed) {
        universe_.drawLensed(view, lens, time_);
    } else {
        universe_.drawBackground(view, painter_, scene_.isFree(), faint ? 0.3f : 1.0f);
    }
    // Al acercarse, lo de fuera se desvanece: desde dentro solo se ve con la luz trazada.
    const float near = Clamp((eyeDistance - 1.0f) / 1.5f, 0.0f, 1.0f);
    const float shown = near * near * (3.0f - 2.0f * near);
    if (shown > 0.0f) {
        asteroids_.draw(view, bend, shown);
        scene_.drawSolid(painter_, lensed);
        universe_.drawStars(view, ship_.forward(), warp_, lensed, bend, shown);  // tras los sólidos, para que estos las tapen
        scene_.drawLights(view, painter_, shown);
        debris_.draw(view, scene_.discZone(), bend);
    }
    const Vector3 inward = Vector3Normalize(scene_.center() - ship_.position());
    shipModel_.draw(ship_, lightDirection(), stretch_ > 1.001f ? tide::deformation(inward, stretch_) : MatrixIdentity());
    shipModel_.drawFlames(ship_, painter_, time_);
    drawPath();
    projectiles_.draw(view);
    particles_.draw(view);
    EndMode3D();
}

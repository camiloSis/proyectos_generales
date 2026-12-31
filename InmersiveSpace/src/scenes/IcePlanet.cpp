#include "scenes/IcePlanet.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/GravityLens.h"

namespace {

const Vector3 kSun = Vector3Normalize({-0.50f, 0.34f, -0.80f});
constexpr int kFlakes = 5000;
constexpr int kChunksPerFrame = 3;    // a máxima velocidad hacen falta unos 20 por segundo
constexpr float kStartHeight = 75.0f;
constexpr float kContact = 2.2f;      // de la nave al suelo
constexpr float kCeiling = 800.0f;    // sobre el terreno
constexpr Color kPowder{215, 230, 245, 210};

}  // namespace

IcePlanet::IcePlanet(const ScenarioResources& resources)
    : FlightScenario(resources),
      terrain_(config::kSeed + 21, {}),
      clouds_(config::kSeed + 22),
      snow_(kFlakes, config::kSeed + 23),
      screen_(GenMeshPlane(2.0f, 2.0f, 1, 1)),
      sky_("lens", "icesky"),
      ice_("ice", "ice"),
      hull_(config::kMaxHull) {
    restart();
}

IcePlanet::~IcePlanet() {
    UnloadMesh(screen_);
}

void IcePlanet::restart() {
    Vector3 position = ship_.position();
    position.y = terrain_.heightAt(position) + kStartHeight;
    // Fuera de cualquier nube.
    clouds_.update(terrain_, position);
    Vector3 normal{};
    Vector3 push{};
    for (int i = 0; i < 20 && clouds_.touches(position, 20.0f, normal, push); ++i) position.y -= 10.0f;
    position.y = std::max(position.y, terrain_.heightAt(position) + 15.0f);
    placeShip(position, ship_.yaw(), 0.0f);
}

void IcePlanet::say(const char* text) {
    message_ = text;
    messageTime_ = config::kMessageTime;
}

void IcePlanet::steer(const InputState& input, float dt) {
    InputState steering = input;
    steering.freeFall = false;  // los motores siempre sostienen la nave
    ship_.update(steering, calm(), dt);
}

void IcePlanet::updatePlace(const InputState&, float dt) {
    landedTime_ += dt;
    messageTime_ -= dt;
    if (messageTime_ <= 0.0f) message_.clear();
    repairDelay_ -= dt;
    if (repairDelay_ <= 0.0f) hull_ = std::min(hull_ + config::kHullRepairRate * dt, config::kMaxHull);

    clouds_.update(terrain_, ship_.position());
    hitClouds();
    hitGround();
    const float high = ship_.position().y - terrain_.heightAt(ship_.position()) - kCeiling;
    if (high > 0.0f) ship_.shift({0.0f, -high * (1.0f - std::exp(-2.0f * dt)), 0.0f});

    terrain_.update(ship_.position(), kChunksPerFrame);
    // Ventisca a rachas.
    const float gust = 1.0f + 0.5f * std::sin(time() * 0.37f) * std::sin(time() * 0.23f + 1.0f);
    snow_.update({11.0f * gust, -4.5f, 5.0f * gust}, dt);
}

void IcePlanet::collide(Vector3 normal, bool landable) {
    const float impact = -Vector3DotProduct(ship_.velocity(), normal);
    if (impact < config::kLandingSpeed) {
        ship_.land(normal);
        if (landable && landedTime_ > 2.0f) say("Aterrizaste sobre el hielo. Acelera hacia el cielo para despegar.");
        landedTime_ = 0.0f;
        return;
    }
    const float speed = std::min(Vector3Length(ship_.velocity()), config::kTurboSpeed);
    particles().explode(ship_.position() - normal * kContact, 4.5f, 45, kPowder);
    play(SoundCue::Crash, 0.5f + 0.4f * ship_.turbo());
    shake(0.45f + 0.5f * ship_.turbo());
    ship_.bounce(normal, config::kKnockSpeed + ship_.speed() * 0.3f);
    // El roce de costado daña menos que un golpe de frente.
    hull_ -= (config::kCrashDamage + config::kCrashDamagePerSpeed * speed) * std::min(impact / speed + 0.2f, 1.0f);
    repairDelay_ = config::kHullRepairDelay;
    if (hull_ > 0.0f) return;
    hull_ = config::kMaxHull;
    play(SoundCue::Explosion, 0.8f);
    restart();
    say("Blindaje agotado: la nave se reparó en un lugar seguro.");
}

void IcePlanet::hitGround() {
    const Vector3 position = ship_.position();
    const float above = position.y - terrain_.heightAt(position);
    if (above > kContact * 3.0f) return;
    const Vector3 normal = terrain_.normalAt(position);
    const float gap = above * normal.y;  // en una pendiente el suelo está más cerca
    if (gap >= kContact) return;
    ship_.shift({0.0f, (kContact - gap) / std::max(normal.y, 0.3f), 0.0f});
    collide(normal, true);
}

void IcePlanet::hitClouds() {
    Vector3 normal{};
    Vector3 push{};
    if (!clouds_.touches(ship_.position(), kContact, normal, push)) return;
    ship_.shift(push);
    collide(normal, false);
}

void IcePlanet::shiftPlace(Vector3 offset) {
    terrain_.shift(offset);
    snow_.shift(offset);
    clouds_.update(terrain_, ship_.position());
}

void IcePlanet::travel(float warp, float dt) {
    FlightScenario::travel(warp, dt);
    snow_.update(ship_.forward() * (-warp * config::kTravelStarSpeed * 0.3f) + Vector3{11.0f, -4.5f, 5.0f}, dt);
}

std::string IcePlanet::status() const {
    const float above = ship_.position().y - terrain_.heightAt(ship_.position()) - kContact;
    return TextFormat("Sobre el hielo: %.0f", static_cast<double>(std::max(above, 0.0f)));
}

Vector3 IcePlanet::lightDirection() const {
    return Vector3Normalize(kSun * 0.7f + Vector3{0.0f, 0.9f, 0.0f} - ship_.forward() * 0.6f);
}

void IcePlanet::drawPlace(const Camera3D& view) {
    if (sky_.ready()) {
        sky_.set("sun", kSun);
        drawLensScreen(sky_, screen_, view, 1.0f);
    }
    ice_.set("sun", kSun);
    ice_.set("eye", view.position);
    ice_.set("viewRadius", Terrain::kViewRadius);
    rlDrawRenderBatchActive();
    ice_.set("cloud", 0);
    terrain_.draw(view, ice_);
    ice_.set("cloud", 1);
    clouds_.draw(ice_);
}

void IcePlanet::drawOver(const Camera3D& view) {
    snow_.draw(view, ship_.velocity());
}

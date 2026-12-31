#include "scenes/Gargantua.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"
#include "systems/Collision.h"
#include "systems/Tide.h"
#include "world/Kerr.h"

namespace {

constexpr float kDiscOuter = 11.0f;
constexpr float kElevation = 0.11f;  // radianes sobre el disco al llegar: casi de canto
constexpr float kSpinRate = 0.25f;   // por segundo, con las flechas
constexpr double kAuPerSolarMass = 1.97413e-8;  // radio de Schwarzschild de un Sol: 2,953 km
constexpr float kHottest = 12000.0f;  // kelvin en el borde interior del disco realista
constexpr float kHeatRate = 1.0f;    // por segundo
constexpr float kDiscFade = 1.0f;    // por segundo
constexpr float kGoalRate = 0.6f;    // por segundo, al tocar D
constexpr float kDopplerRate = 1.6f; // por segundo, al activarlo o quitarlo
const Vector3 kDiscAxis = Vector3Normalize({0.13f, 0.99f, 0.0f});

}  // namespace

Gargantua::Gargantua(const ScenarioResources& resources, const SceneSpec& spec)
    : FlightScenario(resources),
      sky_(loadSky(spec.panoramas.other, true)),  // está en el otro universo
      lens_(spec.spin >= 0.0f),
      stars_(config::kNearStars, config::kNearStarRange, 0.12f, config::kSeed + 4) {
    view_.active = true;
    view_.radius = spec.radius;
    view_.disc = true;
    view_.cinematic = true;
    view_.doppler = 0.0f;
    view_.discAxis = kDiscAxis;
    view_.discSide = Vector3Normalize(Vector3CrossProduct(kDiscAxis, {0.0f, 0.0f, 1.0f}));
    view_.discOuter = kDiscOuter;
    view_.color = spec.color;
    placeShip({0.0f, spec.arrival * std::sin(kElevation), spec.arrival * std::cos(kElevation)}, 0.0f, -kElevation);
    before_ = ship_.position();
    view_.rotating = spec.spin >= 0.0f && lens_.canRotate();  // sin su shader queda el agujero sin giro
    auPerRadius_ = static_cast<float>(spec.solarMasses * kAuPerSolarMass);
    realSpin_ = std::max(spec.spin, 0.0f);
    view_.hottest = kHottest;
    realistic_ = wanted_ = view_.rotating;
    view_.doppler = view_.heat = realistic_ ? 1.0f : 0.0f;
    setSpin(view_.rotating ? realSpin_ : 0.0f);
}

void Gargantua::setSpin(float spin) {
    view_.spin = Clamp(spin, 0.0f, kerr::kMaxSpin);
    view_.discInner = kerr::innerStableOrbit(view_.spin);
    view_.discRate = kerr::orbitRate(view_.spin, view_.discInner) * config::kHoleLightSpeed / view_.radius;
    updateGravity();
}

float Gargantua::horizon() const {
    if (!view_.rotating) return view_.radius;
    const float up = Vector3DotProduct(Vector3Normalize(ship_.position() - view_.center), view_.discAxis);
    return view_.radius * kerr::horizonAlong(view_.spin, up);
}

float Gargantua::distance() const {
    return Vector3Distance(ship_.position(), view_.center) / horizon();
}

void Gargantua::updateGravity() {
    gravity_.clear();
    const float mu = 0.5f * config::kHoleLightSpeed * config::kHoleLightSpeed * view_.radius;
    // Con giro el horizonte es menor: la misma masa atrae igual de lejos.
    gravity_.add({view_.center, horizon(), mu, true, 0.0f});
}

void Gargantua::say(const char* text) {
    message_ = text;
    messageTime_ = config::kMessageTime;
}

void Gargantua::setRealistic(bool realistic) {
    realistic_ = wanted_ = realistic;
    shadowView_ = false;
    goal_ = realistic ? realSpin_ : 0.0f;
    say(realistic ? "Modo realista: gira, el disco es más caliente y brilla más el lado que se acerca."
                  : "Modo película: sin Doppler, disco menos caliente y sombra redonda.");
}

void Gargantua::report(HoleFlight::Event event) {
    if (event == HoleFlight::Event::None) return;
    if (event != HoleFlight::Event::GravityBack) play(SoundCue::Portal, 0.9f);
    say(HoleFlight::message(event));
}

void Gargantua::steer(const InputState& input, float dt) {
    before_ = ship_.position();
    if (view_.rotating) updateGravity();  // el horizonte está achatado: depende de la dirección
    flight_.steer(ship_, input, gravity_, view_.center, horizon(), dt);
}

void Gargantua::updatePlace(const InputState& input, float dt) {
    messageTime_ -= dt;
    if (messageTime_ <= 0.0f) message_.clear();
    if (flight_.active()) {
        report(flight_.settle(ship_, before_, view_.center, horizon(), dt));
    } else if (distance() < 1.0f || collision::sweepSphere(before_, ship_.position(), view_.center, horizon()) >= 0.0f) {
        report(flight_.enter(ship_, view_.center, horizon()));
    }
    if (input.action) wanted_ = !wanted_;
    if (view_.rotating) {
        if (input.mode) setRealistic(!realistic_);
        if (input.tapRight) {
            shadowView_ = !shadowView_;
            if (shadowView_) usualSpin_ = goal_ >= 0.0f ? goal_ : view_.spin;
            goal_ = shadowView_ ? kerr::kMaxSpin : usualSpin_;
        }
        const float warming = kHeatRate * dt;
        view_.heat += std::clamp((realistic_ ? 1.0f : 0.0f) - view_.heat, -warming, warming);
        const float fade = kDiscFade * dt;
        view_.discShown += std::clamp((shadowView_ ? 0.0f : 1.0f) - view_.discShown, -fade, fade);
        if (input.adjust != 0.0f) {
            goal_ = -1.0f;
            setSpin(view_.spin + input.adjust * kSpinRate * dt);
        } else if (goal_ >= 0.0f) {
            const float step = kGoalRate * dt;
            setSpin(view_.spin + std::clamp(goal_ - view_.spin, -step, step));
            if (view_.spin == goal_) goal_ = -1.0f;
        }
    }
    turned_ += view_.discRate * dt;
    const float step = kDopplerRate * dt;
    view_.doppler += std::clamp((wanted_ ? 1.0f : 0.0f) - view_.doppler, -step, step);
    stars_.update(ship_.position());
}

void Gargantua::shiftPlace(Vector3 offset) {
    view_.center += offset;
    before_ += offset;
    stars_.shift(offset);
    updateGravity();
}

void Gargantua::travel(float warp, float dt) {
    FlightScenario::travel(warp, dt);
    turned_ += view_.discRate * dt;
    stars_.shift(ship_.forward() * (-warp * config::kTravelStarSpeed * dt));
    stars_.update(ship_.position());
}

std::string Gargantua::status() const {
    std::string text = TextFormat("Al centro: %.*f radios", distance() < 10.0f ? 2 : 0, static_cast<double>(distance()));
    if (auPerRadius_ > 0.0f) {
        const float au = Vector3Distance(ship_.position(), view_.center) / view_.radius * auPerRadius_;
        text += TextFormat(" (%.*f UA)", au < 10.0f ? 2 : 0, static_cast<double>(au));
    }
    if (view_.rotating) text += realistic_ ? "    Modo: realista" : "    Modo: película";
    text += wanted_ ? "    Doppler: sí" : "    Doppler: no";
    if (view_.rotating) text += TextFormat("    Giro: %.2f", static_cast<double>(view_.spin));
    return text;
}

const char* Gargantua::help() const {
    return view_.rotating ? "R: película/realista    Toca D: ver la sombra    Flechas izq./der.: giro    E: Doppler    F: caída libre    M: destinos    N: sonido    Esc: pausa"
                          : "E: efecto Doppler    F: caída libre    M: destinos    N: sonido    Esc: pausa";
}

std::vector<ScenarioLabel> Gargantua::labels() const {
    if (distance() < kDiscOuter) return {};
    return {{"Gargantúa", view_.center, view_.radius * 5.0f}};
}

Vector3 Gargantua::lightDirection() const {
    // Se levanta y se acerca a la cámara: a contraluz puro la nave sería una silueta.
    const Vector3 toCenter = Vector3Normalize(view_.center - ship_.position());
    return Vector3Normalize(toCenter + Vector3{0.0f, 1.3f, 0.0f} - ship_.forward() * 0.9f);
}

float Gargantua::widening(float dt) {
    fov_ += (HoleFlight::widening(distance(), ship_.turbo()) - fov_) * (1.0f - std::exp(-config::kFovResponse * dt));
    return fov_;
}

Matrix Gargantua::shipShape() const {
    const float stretch = HoleFlight::stretch(distance());
    if (stretch < 1.001f) return MatrixIdentity();
    return tide::deformation(Vector3Normalize(view_.center - ship_.position()), stretch);
}

void Gargantua::drawPlace(const Camera3D& view) {
    const Skybox& sky = *sky_;
    if (!lens_.ready()) {  // sin el shader queda el cielo
        sky.draw(view, false, 1.0f);
        return;
    }
    view_.eye = HoleFlight::eye(ship_.position(), view.position, distance());
    lens_.draw(view, view_, sky.texture(), sky.texture(), turned_ / view_.discRate);
    // Las estrellas cercanas se desvanecen al acercarse: dentro solo se ve la luz trazada.
    const float near = Clamp((Vector3Distance(view_.eye, view_.center) / horizon() - 1.0f) / 1.5f, 0.0f, 1.0f);
    const float shown = near * near * (3.0f - 2.0f * near);
    if (shown <= 0.0f) return;
    const Vector4 bend{view_.center.x, view_.center.y, view_.center.z, view_.radius};
    stars_.draw(view, ship_.forward() * (warp() * config::kNearStarStreak), shown, bend);
}

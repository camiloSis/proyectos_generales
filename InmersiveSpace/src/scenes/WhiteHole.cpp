#include "scenes/WhiteHole.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"
#include "systems/Collision.h"
#include "world/BodyPainter.h"
#include "world/SkyPair.h"

namespace {

constexpr float kClosest = 1.002f;    // radios: margen para la precisión de los números
constexpr float kTouching = 1.1f;    // desde aquí se considera que llegó a las puertas
constexpr float kEyeClosest = 1.02f;  // la cámara va detrás de la nave y no debe quedar dentro
constexpr float kHeldTime = 1.5f;     // segundos que una roca aguanta antes de que la arrastren
constexpr float kRockLife = 40.0f;
constexpr float kRockGone = 16.0f;    // radios
constexpr float kRockSize = 5.0f;
constexpr float kRockSpeed = 260.0f;

float beta(float r) {
    return 1.0f / std::sqrt(std::max(r, 1.0f));
}

}  // namespace

WhiteHole::WhiteHole(const ScenarioResources& resources, const SceneSpec& spec)
    : FlightScenario(resources), sky_(loadSky(spec.panoramas.home, false)), outflow_(config::kSeed + 70) {
    view_.active = true;
    view_.radius = spec.radius;
    view_.color = spec.color;
    view_.white = true;
    view_.halo = 0.9f;
    const float mu = 0.5f * config::kHoleLightSpeed * config::kHoleLightSpeed * view_.radius;
    gravity_.add({view_.center, view_.radius, mu, true, 0.0f});
    placeShip({0.0f, 0.0f, spec.arrival}, 0.0f, 0.0f);
}

void WhiteHole::say(const char* text) {
    message_ = text;
    messageTime_ = config::kMessageTime;
}

float WhiteHole::distance() const {
    return Vector3Distance(ship_.position(), view_.center) / view_.radius;
}

float WhiteHole::inwardLimit(float r) {
    // Lejos la nave del juego ya viaja más rápido que la luz: el límite crece igual.
    return (1.0f - beta(r)) * config::kHoleLightSpeed * Clamp(r / config::kHoleFar, 1.0f, config::kHoleFarPace);
}

Vector3 WhiteHole::heldBack(Vector3 from, Vector3 to, float dt) const {
    const float was = Vector3Distance(from, view_.center) / view_.radius;
    const float now = Vector3Distance(to, view_.center) / view_.radius;
    const float least = std::max(was - inwardLimit(was) * dt / view_.radius, kClosest);
    // Un paso largo podría atravesarlo de lado a lado.
    const bool through = collision::sweepSphere(from, to, view_.center, view_.radius) >= 0.0f;
    if (now >= least && !through) return to;
    return view_.center + Vector3Normalize((through ? from : to) - view_.center) * (least * view_.radius);
}

void WhiteHole::steer(const InputState& input, float dt) {
    const Vector3 before = ship_.position();
    const float share = HoleFlight::engineShare(input, Vector3Length(gravity_.accelerationAt(before)));
    GravityField& gravity = gravity_;
    gravity.clear();
    const float mu = 0.5f * config::kHoleLightSpeed * config::kHoleLightSpeed * view_.radius;
    gravity.add({view_.center, view_.radius, mu * share, true, 0.0f});
    flight_.steer(ship_, input, gravity, view_.center, view_.radius, dt);
    gravity.clear();
    gravity.add({view_.center, view_.radius, mu, true, 0.0f});
    HoleFlight::grip(ship_, input, share, dt);

    const Vector3 allowed = heldBack(before, ship_.position(), dt);
    if (Vector3Distance(allowed, ship_.position()) <= 0.0f) return;
    ship_.shift(allowed - ship_.position());
    ship_.resist(Vector3Normalize(allowed - view_.center), inwardLimit(distance()));
}

void WhiteHole::throwRock() {
    Rock* free = &rocks_[0];
    for (Rock& rock : rocks_) {
        if (!rock.active) {
            free = &rock;
            break;
        }
        if (rock.age > free->age) free = &rock;
    }
    const float away = Vector3Distance(ship_.position(), view_.center);
    *free = {};
    free->active = true;
    free->position = ship_.position() + ship_.forward() * 12.0f;
    free->velocity = ship_.forward() * std::max(kRockSpeed, 0.3f * away);
    ++thrown_;
    play(SoundCue::Shot, 0.4f);
}

void WhiteHole::updateRocks(float dt) {
    const float unit = view_.radius / config::kHoleLightSpeed;
    for (Rock& rock : rocks_) {
        if (!rock.active) continue;
        rock.age += dt;
        const Vector3 before = rock.position;
        if (rock.swept) {
            // Sale con el resto de la materia: r^(3/2) sube a ritmo constante.
            const Vector3 offset = before - view_.center;
            const float r = Vector3Length(offset) / view_.radius;
            const float next = std::pow(std::pow(r, 1.5f) + 1.5f * dt / unit, 2.0f / 3.0f);
            rock.position = view_.center + offset * (next / r);
            rock.active = next < kRockGone;
            continue;
        }
        gravity_.advance(rock.position, rock.velocity, dt);
        const Vector3 allowed = heldBack(before, rock.position, dt);
        const float r = Vector3Distance(allowed, view_.center) / view_.radius;
        if (Vector3Distance(allowed, rock.position) > 0.0f) {
            const Vector3 up = Vector3Normalize(allowed - view_.center);
            const float into = Vector3DotProduct(rock.velocity, up), limit = inwardLimit(r);
            if (into < -limit) rock.velocity -= up * (into + limit);
            rock.position = allowed;
        }
        if (r < kTouching) rock.held += dt;
        if (rock.held > kHeldTime) {
            rock.swept = true;
            ++returned_;
            play(SoundCue::Crash, 0.35f);
            say("La roca no pudo entrar: la materia que sale se la lleva de vuelta.");
        }
        if (rock.age > kRockLife) rock.active = false;
    }
}

void WhiteHole::updatePlace(const InputState& input, float dt) {
    messageTime_ -= dt;
    if (messageTime_ <= 0.0f) message_.clear();
    if (input.probe) throwRock();
    updateRocks(dt);
    outflow_.update(dt, view_.radius / config::kHoleLightSpeed);
    if (!warned_ && distance() < 1.15f) {
        warned_ = true;
        say("Aquí ni la luz avanza hacia dentro: por mucho que aceleres, nunca llegarás al horizonte.");
    } else if (warned_ && distance() > 3.0f) {
        warned_ = false;
    }
}

void WhiteHole::shiftPlace(Vector3 offset) {
    view_.center += offset;
    for (Rock& rock : rocks_) rock.position += offset;
    const float mu = 0.5f * config::kHoleLightSpeed * config::kHoleLightSpeed * view_.radius;
    gravity_.clear();
    gravity_.add({view_.center, view_.radius, mu, true, 0.0f});
}

void WhiteHole::travel(float warp, float dt) {
    FlightScenario::travel(warp, dt);
    outflow_.update(dt, view_.radius / config::kHoleLightSpeed);
}

std::string WhiteHole::status() const {
    const float r = distance();
    return TextFormat("Al centro: %.*f radios", r < 1.1f ? 4 : r < 10.0f ? 2 : 0, static_cast<double>(r));
}

const char* WhiteHole::help() const {
    return "G: lanzar una roca    F: caída libre    M: destinos    N: sonido    Esc: pausa";
}

std::vector<ScenarioLabel> WhiteHole::labels() const {
    if (distance() < 6.0f) return {};
    return {{"Agujero blanco", view_.center, view_.radius * 2.8f}};
}

std::vector<ScenarioReadout> WhiteHole::readouts() const {
    const float r = distance();
    std::vector<ScenarioReadout> rows{{"La materia sale a", TextFormat("%.2f c", static_cast<double>(beta(r)))},
                                      {"Límite hacia dentro", TextFormat("%.3f c", static_cast<double>(1.0f - beta(r)))}};
    if (thrown_ > 0) {
        rows.push_back({"Rocas devueltas", TextFormat("%d de %d", returned_, thrown_)});
        rows.push_back({"Rocas que entraron", "0"});
    }
    return rows;
}

Vector3 WhiteHole::lightDirection() const {
    // Ilumina el agujero, pero a contraluz puro la nave sería una silueta.
    const Vector3 toCenter = Vector3Normalize(view_.center - ship_.position());
    return Vector3Normalize(toCenter + Vector3{0.0f, 1.0f, 0.0f} - ship_.forward() * 0.9f);
}

void WhiteHole::drawPlace(const Camera3D& view) {
    if (!lens_.ready()) {  // sin el shader, una esfera brillante
        sky_->draw(view, false, 1.0f);
        resources().painter.star(view_.center, view_.radius, 0.0f, view_.color, 9.0f, 0.3f);
        return;
    }
    const Vector3 offset = view.position - view_.center;
    const float away = Vector3Length(offset) / view_.radius;
    view_.eye = away < kEyeClosest ? view_.center + offset * (kEyeClosest / std::max(away, 1e-3f)) : view.position;
    lens_.draw(view, view_, sky_->texture(), sky_->texture(), time());
    for (const Rock& rock : rocks_) {
        if (!rock.active) continue;
        // De lejos se dibuja más grande, para poder seguirla.
        const float size = std::max(kRockSize, 0.008f * Vector3Distance(rock.position, view.position));
        const Quaternion spin = QuaternionFromAxisAngle(Vector3Normalize({0.3f, 1.0f, 0.2f}), rock.age * 1.7f);
        // Mitad desde el agujero y mitad desde la cámara: a contraluz puro sería un disco negro.
        const Vector3 sun = Vector3Normalize(Vector3Normalize(view_.center - rock.position) + Vector3Normalize(view.position - rock.position) * 0.7f + Vector3{0.0f, 0.6f, 0.0f});
        resources().painter.planet(rock.position, size, spin, Surface::Moon, sun, 1.0f);
    }
}

void WhiteHole::drawOver(const Camera3D& view) {
    outflow_.draw(resources().painter, view.position, view_.center, view_.radius);
}

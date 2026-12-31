#include "systems/HoleFlight.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"

float HoleFlight::pace(float r, float radius) const {
    const float far = Clamp(r / config::kHoleFar, 1.0f, config::kHoleFarPace);
    if (!active_) return far;
    return far * std::min(config::kHolePace * std::max(r, 0.3f) * radius / config::kCruiseSpeed, 1.0f);
}

void HoleFlight::steer(Ship& ship, const InputState& input, const GravityField& gravity, Vector3 center, float radius,
                       float dt) const {
    const float r = Vector3Distance(ship.position(), center) / radius;
    if (active_) {
        InputState steering = input;
        steering.freeFall = false;  // sin gravedad no hay caída libre
        ship.update(steering, calm_, dt, pace(r, radius));
        return;
    }
    const float topSpeed = config::kHoleSlow * (r + (r - 1.0f) * (r - 1.0f)) * radius;
    ship.update(input, gravity, dt, pace(r, radius), topSpeed);
}

HoleFlight::Event HoleFlight::enter(Ship& ship, Vector3 center, float radius) {
    active_ = true;
    ship.settle(pace(Vector3Distance(ship.position(), center) / radius, radius));
    return Event::Entered;
}

HoleFlight::Event HoleFlight::settle(Ship& ship, Vector3 before, Vector3 center, float radius, float dt, bool solid) {
    ship.loseDrift(1.0f - std::exp(-config::kHoleSettle * dt));
    const float was = Vector3Distance(before, center) / radius;
    const float now = Vector3Distance(ship.position(), center) / radius;
    if (solid && now < config::kHoleCore) {
        // Resbala alrededor de la singularidad.
        const Vector3 offset = ship.position() - center;
        const Vector3 outward = now > 0.0f ? Vector3Normalize(offset) : Vector3Negate(ship.forward());
        ship.shift(outward * (config::kHoleCore * radius) - offset);
    } else if (now > config::kHoleExit) {
        active_ = false;
        return Event::GravityBack;
    } else if ((was < 1.0f) != (now < 1.0f)) {
        return now < 1.0f ? Event::BackInside : Event::BackOutside;
    }
    return Event::None;
}

float HoleFlight::engineShare(const InputState& input, float pull) {
    constexpr float kMargin = 0.6f;  // parte de la potencia que llega a gastar la gravedad
    if (input.throttle == 0.0f && input.strafe == 0.0f && !input.turbo) return 1.0f;
    const float power = kMargin * (input.turbo ? config::kTurboPower : config::kEnginePower);
    return pull > power ? power / pull : 1.0f;
}

void HoleFlight::grip(Ship& ship, const InputState& input, float share, float dt) {
    constexpr float kRate = 8.0f;  // por segundo
    const float fraction = (1.0f - share) * (1.0f - std::exp(-kRate * dt));
    ship.loseDrift(fraction);
    if (input.throttle < 0.0f) ship.loseThrust(fraction);
}

const char* HoleFlight::message(Event event) {
    switch (event) {
        case Event::Entered: return "Cruzaste el horizonte de sucesos. Explora el interior y sal cuando quieras.";
        case Event::BackInside: return "Volviste a cruzar el horizonte de sucesos.";
        case Event::BackOutside: return "Saliste del horizonte: solo es posible en el juego.";
        case Event::GravityBack: return "La gravedad del agujero negro vuelve a actuar sobre la nave.";
        case Event::None: break;
    }
    return "";
}

Vector3 HoleFlight::eye(Vector3 ship, Vector3 camera, float r) {
    return ship + (camera - ship) * std::min(r, 1.0f);
}

float HoleFlight::widening(float r, float turbo) {
    const float near = Clamp((1.8f - r) / 1.5f, 0.0f, 1.0f);
    return turbo * config::kTurboFov * (1.0f - near) + config::kHoleFov * near * near * (3.0f - 2.0f * near);
}

float HoleFlight::stretch(float r) {
    const float near = Clamp((0.35f - r) / 0.3f, 0.0f, 1.0f);
    return 1.0f + (config::kHoleStretch - 1.0f) * near * near;
}

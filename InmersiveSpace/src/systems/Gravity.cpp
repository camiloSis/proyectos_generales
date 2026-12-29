#include "systems/Gravity.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "raymath.h"

namespace {

constexpr int kMaxSteps = 48;
constexpr float kStepFraction = 0.06f;  // del tiempo característico

// Distancia que cuenta para la fuerza: en un agujero negro se mide desde el horizonte.
float effectiveDistance(const Attractor& body, float distance) {
    return body.hole ? std::max(distance - body.radius, body.radius * 0.05f) : std::max(distance, body.radius);
}

}  // namespace

float gravityOf(const Attractor& body, float distance) {
    if (body.reach > 0.0f && distance >= body.reach) return 0.0f;
    const float d = effectiveDistance(body, distance);
    const float edge = body.reach > 0.0f ? 1.0f / (body.reach * body.reach) : 0.0f;
    return body.mu * (1.0f / (d * d) - edge);
}

float circularSpeed(const Attractor& body, float distance) {
    return std::sqrt(gravityOf(body, distance) * distance);
}

void GravityField::clear() {
    bodies_.clear();
    frame_ = {};
}

void GravityField::add(const Attractor& body) {
    if (body.mu > 0.0f) bodies_.push_back(body);
}

void GravityField::holdStill(Vector3 center) {
    frame_ = {};
    Vector3 total{};
    for (const Attractor& body : bodies_) {
        const Vector3 offset = body.position - center;
        const float distance = Vector3Length(offset);
        if (distance > body.radius) total += offset * (gravityOf(body, distance) / distance);
    }
    frame_ = Vector3Negate(total);
}

GravityField::Sample GravityField::sample(Vector3 position) const {
    Sample result{frame_, std::numeric_limits<float>::max(), false};
    for (const Attractor& body : bodies_) {
        const Vector3 offset = body.position - position;
        const float distance = Vector3Length(offset);
        const float pull = gravityOf(body, distance);
        if (distance < body.radius) result.inside = true;
        if (pull <= 0.0f || distance < 0.001f) continue;
        result.acceleration += offset * (pull / distance);
        result.timescale = std::min(result.timescale, std::sqrt(effectiveDistance(body, distance) / pull));
    }
    return result;
}

Vector3 GravityField::accelerationAt(Vector3 position) const {
    return sample(position).acceleration;
}

Pull GravityField::pullAt(Vector3 position) const {
    Pull result;
    result.acceleration = accelerationAt(position);
    float strongest = 0.0f;
    for (const Attractor& body : bodies_) {
        const float distance = Vector3Distance(body.position, position);
        const float pull = gravityOf(body, distance);
        if (pull <= strongest) continue;
        strongest = pull;
        result.main = &body;
        result.circularSpeed = circularSpeed(body, distance);
    }
    return result;
}

bool GravityField::advance(Vector3& position, Vector3& velocity, float dt) const {
    // Integrador leapfrog: conserva la energía, así las órbitas no se abren ni se cierran.
    Sample here = sample(position);
    float remaining = dt;
    while (remaining > 0.0f) {
        const float step = std::min(remaining, std::max(here.timescale * kStepFraction, dt / kMaxSteps));
        velocity += here.acceleration * (step * 0.5f);
        position += velocity * step;
        here = sample(position);
        if (here.inside) return true;
        velocity += here.acceleration * (step * 0.5f);
        remaining -= step;
    }
    return false;
}

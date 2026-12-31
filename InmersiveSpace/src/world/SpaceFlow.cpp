#include "world/SpaceFlow.h"

#include <algorithm>
#include <cmath>
#include <random>

#include "raymath.h"
#include "world/BodyPainter.h"

namespace {

constexpr float kReach = 20.0f;  // radios desde los que se dibuja
const float kDeepest = std::pow(kReach, 1.5f);
constexpr int kMotes = 1100;
constexpr int kNear = 260;
constexpr float kNearSide = 2.6f;    // radios que mide el cubo que rodea a la nave
constexpr float kRingStep = 5.0f;    // de r^(3/2): entre dos anillos pasa siempre el mismo tiempo
constexpr int kRings = 17, kRingSides = 96, kSpokes = 24, kSpokeParts = 14;
constexpr float kTrail = 0.35f;      // radios de estela a la velocidad de la luz
constexpr float kFadeRate = 1.6f;    // por segundo
constexpr float kCore = 0.08f;
// Plano de la rejilla: inclinado respecto al disco y a la llegada, para que se vean los tres.
const Vector3 kNormal = Vector3Normalize({0.12f, 0.76f, 0.64f});
const Vector3 kAcross = Vector3Normalize(Vector3CrossProduct(kNormal, {0.0f, 0.0f, 1.0f}));
const Vector3 kAlong = Vector3CrossProduct(kNormal, kAcross);

float radiusAt(float depth) {
    return std::pow(std::max(depth, 0.0f), 2.0f / 3.0f);
}

// Trazo con el mismo grosor en pantalla de cerca y de lejos; thick: en milésimas de la distancia.
void stroke(const BodyPainter& painter, Vector3 eye, Vector3 from, Vector3 to, float thick, Color color) {
    painter.line(from, to, Vector3Distance(eye, from) * thick * 0.001f, color);
}

// Azul lejos, blanco cerca de la velocidad de la luz y rojo cuando la supera.
Color colorAt(float r, float alpha) {
    const float beta = SpaceFlow::speed(r);
    constexpr Color kSlow{40, 120, 255, 255}, kFast{200, 250, 255, 255}, kBeyond{255, 60, 40, 255};
    const Color color = beta < 1.0f ? ColorLerp(kSlow, kFast, Clamp((beta - 0.22f) / 0.78f, 0.0f, 1.0f)) : kBeyond;
    return Fade(color, Clamp(alpha, 0.0f, 1.0f));
}

// Se desvanece en el borde exterior y junto al centro.
float edges(float r) {
    return Clamp((kReach - r) / 4.0f, 0.0f, 1.0f) * Clamp((r - kCore) / 0.2f, 0.0f, 1.0f);
}

Vector3 onPlane(float angle) {
    return kAcross * std::cos(angle) + kAlong * std::sin(angle);
}

float wrap(float value) {
    return value - std::floor(value);
}

}  // namespace

SpaceFlow::SpaceFlow(unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> any(0.0f, 1.0f);
    motes_.reserve(kMotes);
    for (int i = 0; i < kMotes; ++i) {
        const float z = 2.0f * any(rng) - 1.0f, a = 2.0f * PI * any(rng), flat = std::sqrt(1.0f - z * z);
        motes_.push_back({{flat * std::cos(a), flat * std::sin(a), z}, any(rng) * kDeepest});
    }
    near_.reserve(kNear);
    for (int i = 0; i < kNear; ++i) near_.push_back({any(rng), any(rng), any(rng)});
}

float SpaceFlow::speed(float r) {
    return 1.0f / std::sqrt(std::max(r, 1e-4f));
}

void SpaceFlow::update(float dt, float unit, Vector3 ship) {
    shown_ = Clamp(shown_ + (wanted_ ? kFadeRate : -kFadeRate) * dt, 0.0f, 1.0f);
    if (shown_ > 0.0f) {
        const float light = dt / unit;  // radios que recorre la luz en este cuadro
        fallen_ = std::fmod(fallen_ + 1.5f * light, kDeepest);
        const float r = Vector3Length(ship);
        const Vector3 drop = r > kCore ? ship * (-std::min(speed(r), 2.0f) * light / r) : Vector3{};
        const Vector3 passed = (drop - (ship - ship_)) / kNearSide;  // vistas desde la nave
        for (Vector3& p : near_) p = {wrap(p.x + passed.x), wrap(p.y + passed.y), wrap(p.z + passed.z)};
    }
    ship_ = ship;
}

void SpaceFlow::drawGrid(const BodyPainter& painter, Vector3 eye, Vector3 center, float radius) const {
    const float phase = std::fmod(fallen_, kRingStep);
    for (int k = 1; k <= kRings; ++k) {
        const float r = radiusAt(kRingStep * static_cast<float>(k) - phase);
        const float alpha = 0.8f * edges(r) * shown_;
        if (alpha <= 0.0f) continue;
        const Color color = colorAt(r, alpha);
        for (int i = 0; i < kRingSides; ++i) {
            const float step = 2.0f * PI / static_cast<float>(kRingSides);
            stroke(painter, eye, center + onPlane(step * static_cast<float>(i)) * (r * radius),
                         center + onPlane(step * static_cast<float>(i + 1)) * (r * radius), 2.6f, color);
        }
    }
    for (int i = 0; i < kSpokes; ++i) {
        const Vector3 out = onPlane(2.0f * PI * static_cast<float>(i) / static_cast<float>(kSpokes));
        for (int j = 0; j < kSpokeParts; ++j) {
            const float from = kReach * std::pow(static_cast<float>(j) / kSpokeParts, 2.0f) + kCore;
            const float to = kReach * std::pow(static_cast<float>(j + 1) / kSpokeParts, 2.0f) + kCore;
            const float r = 0.5f * (from + to);
            stroke(painter, eye, center + out * (from * radius), center + out * (to * radius), 1.8f, colorAt(r, 0.35f * edges(r) * shown_));
        }
    }
}

void SpaceFlow::drawHorizon(const BodyPainter& painter, Vector3 eye, Vector3 center, float radius) const {
    // Esfera de alambre.
    constexpr int kSides = 64;
    constexpr Color kEdge{120, 255, 210, 255};
    const auto loop = [&](Vector3 middle, Vector3 u, Vector3 v, float thick, float alpha) {
        const float step = 2.0f * PI / static_cast<float>(kSides);
        for (int i = 0; i < kSides; ++i) {
            const float a = step * static_cast<float>(i), b = a + step;
            stroke(painter, eye, middle + u * std::cos(a) + v * std::sin(a), middle + u * std::cos(b) + v * std::sin(b), thick, Fade(kEdge, alpha * shown_));
        }
    };
    // El contorno, visto desde la cámara: es más estrecho que la esfera cuanto más cerca.
    const Vector3 toEye = eye - center;
    const float distance = Vector3Length(toEye);
    if (distance > radius * 1.02f) {
        const Vector3 facing = toEye / distance;
        const Vector3 side = Vector3Normalize(Vector3CrossProduct(facing, std::fabs(facing.y) < 0.9f ? Vector3{0.0f, 1.0f, 0.0f} : Vector3{1.0f, 0.0f, 0.0f}));
        const float sine = radius / distance;
        const float seen = radius * std::sqrt(1.0f - sine * sine);
        loop(center + facing * (radius * sine), side * seen, Vector3CrossProduct(facing, side) * seen, 4.0f, 1.0f);
    }
    loop(center, kAcross * radius, kAlong * radius, 2.6f, 0.9f);  // donde corta la rejilla
    for (int i = 0; i < 4; ++i) loop(center, onPlane(PI * static_cast<float>(i) / 4.0f) * radius, kNormal * radius, 1.6f, 0.35f);
}

void SpaceFlow::draw(const BodyPainter& painter, Vector3 eye, Vector3 center, float radius) const {
    if (shown_ <= 0.0f) return;
    painter.beginBeams();
    drawGrid(painter, eye, center, radius);
    for (const Mote& mote : motes_) {
        const float depth = mote.depth - fallen_;
        const float r = radiusAt(depth < 0.0f ? depth + kDeepest : depth);
        const float alpha = 0.75f * edges(r) * shown_;
        if (alpha <= 0.0f) continue;
        // La estela es más larga cuanto más rápido cae.
        const float tail = r + kTrail * std::min(speed(r), 2.0f);
        stroke(painter, eye, center + mote.direction * (r * radius), center + mote.direction * (tail * radius), 2.2f, colorAt(r, alpha));
    }
    const float r = Vector3Length(ship_);
    if (r > kCore) {
        const Vector3 trail = ship_ * (0.12f * std::min(speed(r), 2.0f) / r);
        for (const Vector3& p : near_) {
            const Vector3 offset = (p - Vector3{0.5f, 0.5f, 0.5f}) * kNearSide;
            const float alpha = 0.6f * Clamp((0.5f * kNearSide - Vector3Length(offset)) / 0.4f, 0.0f, 1.0f) * shown_;
            const Vector3 at = ship_ + offset;
            if (alpha > 0.0f) stroke(painter, eye, center + at * radius, center + (at + trail) * radius, 1.6f, colorAt(Vector3Length(at), alpha));
        }
    }
    drawHorizon(painter, eye, center, radius);
    painter.endBeams();
}

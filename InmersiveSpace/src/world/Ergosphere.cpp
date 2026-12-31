#include "world/Ergosphere.h"

#include <cmath>
#include <random>

#include "raymath.h"
#include "world/BodyPainter.h"
#include "world/Kerr.h"

namespace {

constexpr int kMotes = 260;
constexpr float kNearest = 1.05f, kFarthest = 7.0f;  // en M
constexpr float kFadeRate = 1.6f;                    // por segundo
constexpr Color kEdge{255, 190, 80, 255}, kHorizon{120, 255, 210, 255}, kDragged{150, 200, 255, 255};

// Mismo grosor en pantalla de cerca y de lejos; thick: en milésimas de la distancia.
void stroke(const BodyPainter& painter, Vector3 eye, Vector3 from, Vector3 to, float thick, Color color) {
    painter.line(from, to, Vector3Distance(eye, from) * thick * 0.001f, color);
}

float wrapped(float angle) {
    return std::remainder(angle, 2.0f * PI);
}

}  // namespace

Ergosphere::Ergosphere(unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> any(0.0f, 1.0f);
    motes_.reserve(kMotes);
    for (int i = 0; i < kMotes; ++i) motes_.push_back({kNearest + (kFarthest - kNearest) * std::pow(any(rng), 1.5f), 2.0f * PI * any(rng), 0.0f});
}

void Ergosphere::update(float dt, float unit, float spin) {
    shown_ = Clamp(shown_ + (wanted_ ? kFadeRate : -kFadeRate) * dt, 0.0f, 1.0f);
    spin_ = spin;
    if (shown_ <= 0.0f) return;
    const float passed = dt / unit;
    for (Mote& mote : motes_) {
        mote.rate = kerr::dragRate(spin, mote.r, 0.0f);
        mote.angle = wrapped(mote.angle + mote.rate * passed);
    }
    turned_ = wrapped(turned_ + kerr::dragRate(spin, kerr::ergosphere(spin, 0.0f), 0.0f) * passed);
}

void Ergosphere::draw(const BodyPainter& painter, Vector3 eye, Vector3 center, Vector3 axis, float mass) const {
    if (shown_ <= 0.0f) return;
    const Vector3 u = Vector3Normalize(Vector3CrossProduct(axis, {0.0f, 0.0f, 1.0f}));
    const Vector3 v = Vector3CrossProduct(axis, u);  // u, v, axis: a favor del giro
    const auto at = [&](float r, float cosine, float angle) {
        const float flat = std::sqrt((r * r + spin_ * spin_) * std::max(1.0f - cosine * cosine, 0.0f));
        return center + (u * (std::cos(angle) * flat) + v * (std::sin(angle) * flat) + axis * (r * cosine)) * mass;
    };
    const float horizon = 2.0f * kerr::horizon(spin_);
    const float edge = shown_ * Clamp(spin_ / 0.1f, 0.0f, 1.0f);  // sin giro no existe
    painter.beginBeams();

    constexpr int kSides = 72, kMeridians = 12, kParts = 28;
    const auto parallel = [&](float r, float cosine, float thick, Color color) {
        const float step = 2.0f * PI / static_cast<float>(kSides);
        for (int i = 0; i < kSides; ++i) stroke(painter, eye, at(r, cosine, step * static_cast<float>(i)), at(r, cosine, step * static_cast<float>(i + 1)), thick, color);
    };
    for (const float cosine : {-0.8f, -0.45f, 0.45f, 0.8f}) parallel(kerr::ergosphere(spin_, cosine), cosine, 1.6f, Fade(kEdge, 0.45f * edge));
    parallel(kerr::ergosphere(spin_, 0.0f), 0.0f, 3.4f, Fade(kEdge, edge));
    parallel(horizon, 0.0f, 2.4f, Fade(kHorizon, 0.9f * shown_));
    for (int i = 0; i < kMeridians; ++i) {
        const float angle = turned_ + 2.0f * PI * static_cast<float>(i) / static_cast<float>(kMeridians);
        for (int j = 0; j < kParts; ++j) {
            const float from = std::cos(PI * static_cast<float>(j) / kParts), to = std::cos(PI * static_cast<float>(j + 1) / kParts);
            stroke(painter, eye, at(kerr::ergosphere(spin_, from), from, angle), at(kerr::ergosphere(spin_, to), to, angle), 1.8f, Fade(kEdge, 0.55f * edge));
            if (i % 3 == 0) stroke(painter, eye, at(horizon, from, angle), at(horizon, to, angle), 1.4f, Fade(kHorizon, 0.4f * shown_));
        }
    }
    // Partículas en el ecuador; la estela muestra cuánto las arrastra.
    for (const Mote& mote : motes_) {
        if (mote.r < horizon) continue;
        const float alpha = 0.85f * Clamp((kFarthest - mote.r) / 2.0f, 0.0f, 1.0f) * shown_;
        const float tail = 0.03f + 1.3f * mote.rate;
        constexpr int kPieces = 3;
        for (int i = 0; i < kPieces; ++i) {
            const float from = mote.angle - tail * static_cast<float>(i) / kPieces, to = mote.angle - tail * static_cast<float>(i + 1) / kPieces;
            stroke(painter, eye, at(mote.r, 0.0f, from), at(mote.r, 0.0f, to), 2.2f, Fade(kDragged, alpha * (1.0f - static_cast<float>(i) / kPieces)));
        }
    }
    painter.endBeams();
}

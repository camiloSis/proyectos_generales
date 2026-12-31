#include "world/Outflow.h"

#include <algorithm>
#include <cmath>
#include <random>

#include "raymath.h"
#include "world/BodyPainter.h"

namespace {

constexpr int kMotes = 1500;
constexpr float kReach = 20.0f;  // radios hasta los que se ve
constexpr float kTrail = 0.45f;  // radios de estela a la velocidad de la luz
const float kSpan = std::pow(kReach, 1.5f) - 1.0f;

// Blanca al salir; al alejarse se enfría.
Color colorAt(float r, float alpha) {
    constexpr Color kHot{255, 250, 235, 255}, kWarm{255, 190, 95, 255}, kCool{225, 80, 60, 255};
    const Color color = r < 5.0f ? ColorLerp(kHot, kWarm, (r - 1.0f) / 4.0f) : ColorLerp(kWarm, kCool, Clamp((r - 5.0f) / 11.0f, 0.0f, 1.0f));
    return Fade(color, alpha);
}

}  // namespace

Outflow::Outflow(unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> any(0.0f, 1.0f);
    motes_.reserve(kMotes);
    for (int i = 0; i < kMotes; ++i) {
        const float z = 2.0f * any(rng) - 1.0f, a = 2.0f * PI * any(rng), flat = std::sqrt(1.0f - z * z);
        const float size = 0.6f + 1.6f * std::pow(any(rng), 3.0f);
        motes_.push_back({{flat * std::cos(a), flat * std::sin(a), z}, any(rng) * kSpan, size});
    }
}

void Outflow::update(float dt, float unit) {
    risen_ = std::fmod(risen_ + 1.5f * dt / unit, kSpan);
}

void Outflow::draw(const BodyPainter& painter, Vector3 eye, Vector3 center, float radius) const {
    painter.beginBeams();
    for (const Mote& mote : motes_) {
        const float depth = mote.depth + risen_;
        const float r = std::pow(1.0f + (depth >= kSpan ? depth - kSpan : depth), 2.0f / 3.0f);
        const float alpha = 0.8f * Clamp((kReach - r) / 8.0f, 0.0f, 1.0f);
        const float tail = std::max(r - kTrail / std::sqrt(r), 1.0f);
        const Vector3 head = center + mote.direction * (r * radius);
        // Mismo grosor en pantalla de cerca y de lejos.
        painter.line(center + mote.direction * (tail * radius), head, Vector3Distance(eye, head) * 0.0018f * mote.size, colorAt(r, alpha));
    }
    painter.endBeams();
}

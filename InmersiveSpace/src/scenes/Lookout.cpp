#include "scenes/Lookout.h"

#include <algorithm>

#include "core/Config.h"
#include "raymath.h"

namespace {
constexpr float kFadeRate = 2.5f;  // por segundo
}

Lookout::Lookout(const ScenarioResources& resources, const SceneSpec& spec)
    : FlightScenario(resources),
      skies_(spec.panoramas),
      stars_(config::kNearStars, config::kNearStarRange, 0.12f, config::kSeed + 4) {}

void Lookout::updatePlace(const InputState& input, float dt) {
    if (input.action) wanted_ = !wanted_;
    if (wanted_ != other_) {
        light_ = std::max(light_ - kFadeRate * dt, 0.0f);
        if (light_ <= 0.0f) other_ = wanted_;
    } else {
        light_ = std::min(light_ + kFadeRate * dt, 1.0f);
    }
    stars_.update(ship_.position());
}

void Lookout::travel(float warp, float dt) {
    FlightScenario::travel(warp, dt);
    stars_.shift(ship_.forward() * (-warp * config::kTravelStarSpeed * dt));
    stars_.update(ship_.position());
}

std::string Lookout::status() const {
    return other_ ? "Cielo: el otro universo" : "Cielo: nuestro universo";
}

Vector3 Lookout::lightDirection() const {
    return Vector3Normalize(config::kSunDirection);
}

void Lookout::drawPlace(const Camera3D& view) {
    (other_ ? skies_.other() : skies_.home()).draw(view, false, light_);
    stars_.draw(view, ship_.forward() * (warp() * config::kNearStarStreak), light_, {});
}

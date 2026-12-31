#include "systems/SpinBall.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"
#include "world/Habitat.h"

namespace {

constexpr float kStep = 1.0f / 240.0f;  // a la mayor velocidad, menos que el grosor de una valla
constexpr float kMarkTime = 1.0f / 60.0f;
constexpr std::size_t kMaxMarks = 1200;
constexpr float kBounce = 0.45f;
constexpr float kGrip = 0.75f;          // velocidad a lo largo de la superficie que queda tras un bote
constexpr float kSettleSpeed = 0.7f;    // con un golpe más lento deja de botar
constexpr float kRollDrag = 3.0f;       // m/s²

float along(Vector3 v, Vector3 axis) {
    return Vector3DotProduct(v, axis);
}

// Velocidad del suelo que gira, en un punto.
Vector3 carried(Vector3 position) {
    return Vector3{-position.y, position.x, 0.0f} * habitat::kSpin;
}

}  // namespace

SpinBall::SpinBall() {
    marks_.reserve(kMaxMarks);
}

void SpinBall::launch(Vector3 position, Vector3 velocity, double angle) {
    position_ = habitat::turn(position, angle);
    velocity_ = habitat::turn(velocity, angle) + carried(position_);
    marks_.clear();
    markEvery_ = kMarkTime;
    nextMark_ = flightTime_ = 0.0f;
    thrown_ = flying_ = true;
    rolling_ = false;
    angle_ = angle;
    mark(angle);
}

void SpinBall::mark(double angle) {
    if (flightTime_ < nextMark_ && flying_) return;
    if (marks_.size() == kMaxMarks) {
        for (std::size_t i = 0; i < kMaxMarks / 2; ++i) marks_[i] = marks_[i * 2];
        marks_.resize(kMaxMarks / 2);
        markEvery_ *= 2.0f;
    }
    marks_.push_back({position_, static_cast<float>(std::fmod(angle, 2.0 * static_cast<double>(PI)))});
    nextMark_ = flightTime_ + markEvery_;
}

void SpinBall::update(double angle, float dt) {
    if (!thrown_) return;
    const int steps = std::max(static_cast<int>(std::ceil(dt / kStep)), 1);
    const float h = dt / static_cast<float>(steps);
    for (int i = 0; i < steps; ++i) {
        const double now = angle + static_cast<double>(habitat::kSpin * h) * i;
        rolling_ ? roll(now, h) : step(now, h);
    }
    angle_ = angle + static_cast<double>(habitat::kSpin * dt);
}

void SpinBall::step(double angle, float dt) {
    position_ = position_ + velocity_ * dt;
    const double after = angle + static_cast<double>(habitat::kSpin * dt);
    if (flying_) flightTime_ += dt;

    const Vector3 local = habitat::turn(position_, -after);
    Vector3 place = habitat::unroll(local);
    habitat::Touch touch;
    const bool hit = habitat::touches(place, kRadius, touch);
    if (flying_) {
        if (hit) nextMark_ = 0.0f;  // la estela acaba justo donde toca
        mark(after);
        flying_ = !hit;
    }
    if (hit) {
        const habitat::Axes axes = habitat::axesAt(place.x);
        const Vector3 relative = habitat::turn(velocity_ - carried(position_), -after);
        Vector3 speed{along(relative, axes.around), along(relative, axes.up), relative.z};
        const float into = Vector3DotProduct(speed, touch.normal);
        if (into < 0.0f) {
            speed = (speed - touch.normal * into) * kGrip - touch.normal * (into * kBounce);
            knock_ = std::max(knock_, -into);
        }
        place = place + touch.normal * touch.depth;
        if (touch.ground && -into < kSettleSpeed) {
            rolling_ = true;
            place_ = place;
            pace_ = {speed.x, 0.0f, speed.z};
        }
        const habitat::Axes at = habitat::axesAt(place.x);
        position_ = habitat::turn(habitat::roll(place), after);
        velocity_ = habitat::turn(at.around * speed.x + at.up * speed.y + Vector3{0.0f, 0.0f, speed.z}, after) + carried(position_);
    }
}

void SpinBall::roll(double angle, float dt) {
    const float speed = Vector3Length(pace_);
    pace_ = speed > kRollDrag * dt ? pace_ * (1.0f - kRollDrag * dt / speed) : Vector3{};
    place_ = place_ + pace_ * dt;
    place_.y = kRadius;
    habitat::Touch touch;
    Vector3 raised = place_;
    raised.y += 0.01f;  // sin contar el suelo
    if (habitat::touches(raised, kRadius, touch) && !touch.ground) {
        place_ = place_ + touch.normal * touch.depth;
        place_.y = kRadius;
        pace_ = pace_ - touch.normal * ((1.0f + kBounce) * std::min(Vector3DotProduct(pace_, touch.normal), 0.0f));
        pace_.y = 0.0f;
    }
    const double after = angle + static_cast<double>(habitat::kSpin * dt);
    const habitat::Axes axes = habitat::axesAt(place_.x);
    position_ = habitat::turn(habitat::roll(place_), after);
    velocity_ = habitat::turn(axes.around * pace_.x + Vector3{0.0f, 0.0f, pace_.z}, after) + carried(position_);
}

float SpinBall::speedInside() const {
    return Vector3Distance(velocity_, carried(position_));
}

float SpinBall::speedOutside() const {
    return Vector3Length(velocity_);
}

void SpinBall::trail(std::vector<Vector3>& points, bool spinning, double angle) const {
    points.clear();
    const auto seen = [&](Vector3 position, double at) { return spinning ? habitat::turn(position, angle - at) : position; };
    for (const Mark& m : marks_) points.push_back(seen(m.position, static_cast<double>(m.angle)));
    if (flying_) points.push_back(position_);
}

float SpinBall::bend() const {
    if (marks_.size() < 3) return 0.0f;
    const auto inside = [](const Mark& m) { return habitat::turn(m.position, -static_cast<double>(m.angle)); };
    const Vector3 from = inside(marks_.front());
    const Vector3 chord = inside(marks_.back()) - from;
    const float length = Vector3Length(chord);
    float worst = 0.0f;
    for (const Mark& m : marks_) {
        const Vector3 offset = inside(m) - from;
        worst = std::max(worst, length > 0.01f ? Vector3Length(Vector3CrossProduct(offset, chord)) / length : Vector3Length(offset));
    }
    return worst;
}

float SpinBall::takeKnock() {
    const float knock = knock_;
    knock_ = 0.0f;
    return knock;
}

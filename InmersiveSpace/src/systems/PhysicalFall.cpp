#include "systems/PhysicalFall.h"

#include <algorithm>
#include <cmath>

void PhysicalFall::start(double distance, double unit) {
    start_ = distance;
    unit_ = unit;
    clock_ = 0.0;
    active_ = true;
}

double PhysicalFall::distance() const {
    // r^(3/2) baja a ritmo constante.
    return std::pow(std::max(std::pow(start_, 1.5) - 1.5 * clock_ / unit_, 0.0), 2.0 / 3.0);
}

double PhysicalFall::pace() const {
    // El interior dura unas décimas: se limita a cuántos radios se avanza por segundo de pantalla.
    const double r = std::max(distance(), kEnd);
    const double limit = 0.1 + 0.4 * std::max(r - 1.0, 0.0);
    return std::min(limit * unit_ * std::sqrt(r), 1.0);
}

void PhysicalFall::update(double dt) {
    if (!active_) return;
    constexpr int kSteps = 4;  // el ritmo cambia dentro del cuadro
    for (int i = 0; i < kSteps; ++i) clock_ += pace() * dt / kSteps;
    // Sin pasarse del final.
    clock_ = std::min(clock_, (std::pow(start_, 1.5) - std::pow(kEnd, 1.5)) / 1.5 * unit_);
}

double PhysicalFall::advanced(double r) {
    const double s = std::sqrt(r);
    const auto primitive = [](double q) { return q * q - 2.0 / 3.0 * q * q * q - 2.0 * q + 2.0 * std::log(q + 1.0); };
    return primitive(s) - primitive(1.0);
}

PhysicalFall::Point PhysicalFall::diagram(double r, double v) {
    const double right = std::atan(std::exp(0.5 * v));
    const double left = std::atan((1.0 - r) * std::exp(r - 0.5 * v));
    return {right - left, right + left};
}

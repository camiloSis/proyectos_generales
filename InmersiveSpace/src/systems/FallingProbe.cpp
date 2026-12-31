#include "systems/FallingProbe.h"

#include <algorithm>
#include <cmath>

namespace {

// Con s = sqrt(r / r_s) y d(tiempo de llegada) = dtau / (1 - 1/s), queda
// d ln(s - 1) / dt = -1 / (2 s³), que es suave hasta el horizonte.
double rate(double depth) {
    const double s = 1.0 + std::exp(depth);
    return -0.5 / (s * s * s);
}

}  // namespace

void FallingProbe::release(double distance, double unit) {
    *this = {};
    start_ = std::sqrt(distance);
    depth_ = std::log(start_ - 1.0);
    unit_ = unit;
    active_ = true;
}

void FallingProbe::update(double dt) {
    pulsed_ = false;
    if (!active_) return;
    // Runge-Kutta de orden 4.
    const double h = dt / unit_;
    const double a = rate(depth_), b = rate(depth_ + 0.5 * h * a), c = rate(depth_ + 0.5 * h * b), d = rate(depth_ + h * c);
    depth_ += h * (a + 2.0 * b + 2.0 * c + d) / 6.0;
    watched_ += dt;
    const int seen = static_cast<int>(clock());
    if (seen <= pulses_) return;
    pulses_ = seen;
    pulsed_ = true;
    lastGap_ = watched_ - lastPulse_;
    lastPulse_ = watched_;
    std::copy_backward(history_.begin(), history_.end() - 1, history_.end());
    history_[0] = {watched_, shift()};
}

double FallingProbe::root() const {
    return 1.0 + std::exp(depth_);
}

double FallingProbe::distance() const {
    return root() * root();
}

double FallingProbe::shift() const {
    const double gap = std::exp(depth_);
    return gap / (1.0 + gap);  // 1 - beta
}

double FallingProbe::clock() const {
    const double s = root();
    return std::max(2.0 / 3.0 * unit_ * (start_ * start_ * start_ - s * s * s), 0.0);
}

double FallingProbe::crossingClock() const {
    return 2.0 / 3.0 * unit_ * (start_ * start_ * start_ - 1.0);
}

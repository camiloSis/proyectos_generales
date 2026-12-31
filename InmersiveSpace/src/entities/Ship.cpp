#include "entities/Ship.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"

namespace {

float approach(float value, float target, float maxStep) {
    return value < target ? std::min(value + maxStep, target) : std::max(value - maxStep, target);
}

}  // namespace

Quaternion orientationFrom(float yaw, float pitch, float roll) {
    const Quaternion y = QuaternionFromAxisAngle({0.0f, 1.0f, 0.0f}, yaw);
    const Quaternion x = QuaternionFromAxisAngle({1.0f, 0.0f, 0.0f}, pitch);
    const Quaternion z = QuaternionFromAxisAngle({0.0f, 0.0f, 1.0f}, roll);
    return QuaternionMultiply(QuaternionMultiply(y, x), z);
}

void turnHeading(float& yaw, float& pitch, Vector3 axis, float angle) {
    const Vector3 ahead = Vector3RotateByQuaternion({0.0f, 0.0f, -1.0f}, orientationFrom(yaw, pitch, 0.0f));
    const Vector3 turned = Vector3RotateByAxisAngle(ahead, axis, angle);
    const float maxPitch = config::kMaxPitchDegrees * DEG2RAD;
    yaw = std::atan2(-turned.x, -turned.z);
    pitch = Clamp(std::asin(Clamp(turned.y, -1.0f, 1.0f)), -maxPitch, maxPitch);
}

void Ship::carry(Vector3 center, Vector3 axis, float angle) {
    position_ = center + Vector3RotateByAxisAngle(position_ - center, axis, angle);
    for (Vector3* v : {&knock_, &drift_, &velocity_}) *v = Vector3RotateByAxisAngle(*v, axis, angle);
    turnHeading(yaw_, pitch_, axis, angle);
}

void Ship::resumeEngine(Vector3 ahead, float pace) {
    // Lo que ya se movía hacia adelante pasa a ser velocidad del motor.
    mode_ = FlightMode::Powered;
    speed_ = Clamp(Vector3DotProduct(drift_, ahead) / pace, 0.0f, config::kTurboSpeed);
    drift_ -= ahead * (speed_ * pace);
}

Vector3 Ship::propulsion(float pace) const {
    const Vector3 right = Vector3RotateByQuaternion({1.0f, 0.0f, 0.0f}, orientationFrom(yaw_, pitch_, 0.0f));
    return (forward() * speed_ + right * strafe_) * pace + knock_;
}

void Ship::update(const InputState& input, const GravityField& gravity, float dt, float pace, float topSpeed) {
    if (dt <= 0.0f) return;

    const float maxPitch = config::kMaxPitchDegrees * DEG2RAD;
    yaw_ = std::remainder(yaw_ + input.yaw, 2.0f * PI);
    pitch_ = Clamp(pitch_ + input.pitch, -maxPitch, maxPitch);

    const Quaternion heading = orientationFrom(yaw_, pitch_, 0.0f);
    const Vector3 ahead = Vector3RotateByQuaternion({0.0f, 0.0f, -1.0f}, heading);
    const bool thrust = input.throttle != 0.0f || input.turbo;
    if (mode_ == FlightMode::FreeFall) {
        if (input.freeFall || thrust) resumeEngine(ahead, pace);
    } else if (input.freeFall) {
        mode_ = FlightMode::FreeFall;
        drift_ += propulsion(pace);
        speed_ = 0.0f;
        strafe_ = 0.0f;
        knock_ = {};
    } else if (mode_ == FlightMode::Anchored && (input.throttle > 0.0f || input.turbo || input.strafe != 0.0f)) {
        mode_ = FlightMode::Powered;
    }
    const bool engine = mode_ != FlightMode::FreeFall;

    // Sin teclas se mantiene la velocidad; al soltar el turbo vuelve a crucero.
    if (input.throttle < 0.0f) {
        speed_ = approach(speed_, 0.0f, config::kBraking * dt);
    } else if (input.turbo) {
        speed_ = approach(speed_, config::kTurboSpeed, config::kTurboAcceleration * dt);
    } else if (speed_ > config::kCruiseSpeed) {
        speed_ = approach(speed_, config::kCruiseSpeed, config::kBraking * dt);
    } else if (input.throttle > 0.0f) {
        speed_ = approach(speed_, config::kCruiseSpeed, config::kAcceleration * dt);
    }
    strafe_ += ((engine ? input.strafe : 0.0f) * config::kStrafeSpeed - strafe_) * (1.0f - std::exp(-config::kStrafeResponse * dt));

    // La nave se inclina hacia el lado al que gira o se desplaza.
    const float maxBank = config::kMaxBankDegrees * DEG2RAD;
    const float yawRate = input.yaw / dt;
    const float bank = Clamp(yawRate * 0.35f - input.strafe * 0.4f, -maxBank, maxBank);
    roll_ += (bank - roll_) * (1.0f - std::exp(-config::kBankResponse * dt));

    const Vector3 push = propulsion(pace);
    velocity_ = push + drift_;
    const float fast = Vector3Length(velocity_);
    clock_ = topSpeed > 0.0f && fast > topSpeed ? topSpeed / fast : 1.0f;
    if (mode_ == FlightMode::Anchored) {
        position_ += velocity_ * (dt * clock_);
    } else {
        gravity.advance(position_, velocity_, dt * clock_);
        drift_ = velocity_ - push;
    }
    if (engine && thrust) {
        // El motor corrige la deriva, hasta donde alcanza su potencia.
        const float power = (input.turbo ? config::kTurboPower : config::kEnginePower) * dt;
        const float drift = Vector3Length(drift_);
        drift_ = drift <= power ? Vector3{} : drift_ * (1.0f - power / drift);
        // Frenar del todo la deja anclada.
        if (input.throttle < 0.0f && speed_ <= 0.0f && Vector3Length(drift_) <= 0.0f && std::fabs(strafe_) < 0.5f) {
            mode_ = FlightMode::Anchored;
        }
    }
    knock_ *= std::exp(-config::kKnockDecay * dt);
}

void Ship::place(Vector3 position, float yaw, float pitch) {
    *this = Ship{};
    position_ = position;
    yaw_ = yaw;
    pitch_ = pitch;
}

void Ship::bounce(Vector3 normal, float push) {
    knock_ = normal * push;
    speed_ *= config::kCrashSpeedKept;
    const float into = Vector3DotProduct(drift_, normal);
    drift_ = (into < 0.0f ? drift_ - normal * into : drift_) * config::kCrashSpeedKept;
    mode_ = FlightMode::Powered;
}

void Ship::settle(float pace) {
    velocity_ *= clock_;
    drift_ = velocity_ - propulsion(pace);
    clock_ = 1.0f;
    mode_ = FlightMode::Powered;
}

void Ship::fall(Vector3 velocity) {
    mode_ = FlightMode::FreeFall;
    drift_ = velocity;
    knock_ = {};
    speed_ = strafe_ = 0.0f;
}

void Ship::loseDrift(float fraction) {
    drift_ *= 1.0f - fraction;
}

void Ship::loseThrust(float fraction) {
    speed_ *= 1.0f - fraction;
}

void Ship::push(Vector3 change) {
    drift_ += change;
}

void Ship::resist(Vector3 normal, float limit) {
    for (Vector3* v : {&drift_, &velocity_}) {
        const float into = Vector3DotProduct(*v, normal);
        if (into < -limit) *v -= normal * (into + limit);
    }
}

void Ship::land(Vector3 normal) {
    const float into = Vector3DotProduct(drift_, normal);
    if (into < 0.0f) drift_ -= normal * into;
    drift_ *= 0.9f;  // roce con el suelo
    if (mode_ == FlightMode::FreeFall) mode_ = FlightMode::Powered;
}

float Ship::turbo() const {
    return Clamp((speed_ - config::kCruiseSpeed) / (config::kTurboSpeed - config::kCruiseSpeed), 0.0f, 1.0f);
}

Vector3 Ship::enginePosition(int index) const {
    return position_ + Vector3RotateByQuaternion({index == 0 ? -0.74f : 0.74f, 0.0f, 1.8f}, orientation());
}

Quaternion Ship::orientation() const {
    return orientationFrom(yaw_, pitch_, roll_);
}

Vector3 Ship::forward() const {
    return Vector3RotateByQuaternion({0.0f, 0.0f, -1.0f}, orientationFrom(yaw_, pitch_, 0.0f));
}

void Ship::shift(Vector3 offset) {
    position_ += offset;
}

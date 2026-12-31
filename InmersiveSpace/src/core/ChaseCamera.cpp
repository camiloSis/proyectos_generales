#include "core/ChaseCamera.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "entities/Ship.h"
#include "raymath.h"

ChaseCamera::ChaseCamera() {
    camera_.up = {0.0f, 1.0f, 0.0f};
    camera_.fovy = config::kCameraFov;
    camera_.projection = CAMERA_PERSPECTIVE;
}

void ChaseCamera::snap(const Ship& ship) {
    yaw_ = ship.yaw();
    pitch_ = ship.pitch();
    update(ship, 0.0f);
}

void ChaseCamera::shake(float amount) {
    trauma_ = std::min(trauma_ + amount, 1.0f);
}

void ChaseCamera::widen(float degrees) {
    camera_.fovy = config::kCameraFov + degrees;
}

void ChaseCamera::carry(Vector3 axis, float angle) {
    turnHeading(yaw_, pitch_, axis, angle);
}

void ChaseCamera::raise(float height) {
    camera_.position.y += height;
    camera_.target.y += height;
}

void ChaseCamera::update(const Ship& ship, float dt) {
    const float blend = 1.0f - std::exp(-config::kCameraResponse * dt);
    // remainder toma el camino corto cuando el yaw pasa de PI a -PI.
    yaw_ += std::remainder(ship.yaw() - yaw_, 2.0f * PI) * blend;
    pitch_ += (ship.pitch() - pitch_) * blend;

    const Quaternion rotation = orientationFrom(yaw_, pitch_, 0.0f);
    const Vector3 forward = Vector3RotateByQuaternion({0.0f, 0.0f, -1.0f}, rotation);
    // El "arriba" sale de la misma rotación: así no degenera cerca de ±90°.
    const Vector3 up = Vector3RotateByQuaternion({0.0f, 1.0f, 0.0f}, rotation);

    camera_.up = up;
    camera_.position = ship.position() - forward * config::kCameraDistance + up * config::kCameraHeight;
    camera_.target = ship.position() + forward * config::kCameraLookAhead;

    trauma_ = std::max(trauma_ - dt * 1.4f, 0.0f);
    if (trauma_ <= 0.0f) return;
    shakeTime_ += dt;
    const Vector3 right = Vector3CrossProduct(forward, up);
    const float size = trauma_ * trauma_ * config::kShakeSize;
    const Vector3 offset = right * (std::sin(shakeTime_ * 61.0f) * size) + up * (std::sin(shakeTime_ * 83.0f + 1.0f) * size);
    camera_.position += offset;
    camera_.target -= offset * 1.5f;
}

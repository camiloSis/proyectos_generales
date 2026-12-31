#pragma once

#include "raylib.h"

class Ship;

// Cámara en tercera persona. Suaviza la orientación, no la distancia,
// para que la nave no se aleje de la vista a gran velocidad.
class ChaseCamera {
public:
    ChaseCamera();
    void update(const Ship& ship, float dt);
    // Se pone detrás de la nave de inmediato, sin suavizado.
    void snap(const Ship& ship);
    void shake(float amount);  // 0 a 1; se acumula y se calma sola
    void widen(float degrees);  // suma al campo de visión normal
    void carry(Vector3 axis, float angle);  // gira con la nave, sin suavizado
    void raise(float height);  // sube la vista entera, para no hundirla en el suelo
    const Camera3D& view() const { return camera_; }

private:
    Camera3D camera_{};
    float trauma_ = 0.0f;
    float shakeTime_ = 0.0f;
    float yaw_ = 0.0f;
    float pitch_ = 0.0f;
};

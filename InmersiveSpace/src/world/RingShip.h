#pragma once

#include "core/ShaderMaterial.h"
#include "raylib.h"

// Nave en anillo que gira para simular gravedad. Diseño propio, a la escala de la nave del
// jugador (config::kMetersPerUnit).
class RingShip {
public:
    static constexpr float kRadiusMeters = 32.0f;  // del eje al centro de los módulos
    static constexpr float kPeriod = 11.4f;        // segundos por vuelta

    RingShip();
    ~RingShip();
    RingShip(const RingShip&) = delete;
    RingShip& operator=(const RingShip&) = delete;

    void update(float dt);
    float angle() const { return angle_; }
    // Lo que siente quien va en un módulo, en veces la gravedad de la Tierra.
    float gravity() const;
    static float reach();  // radio exterior, en unidades

    // Distancia de un punto a la superficie; el punto va respecto al centro, con el eje de giro
    // en z y sin girar. Negativa dentro.
    float distance(Vector3 point) const;

    // frame: ejes de la nave en el mundo; el tercero es el de giro. shown: de 0 a 1.
    struct Light {
        Vector3 sun;       // dirección hacia él
        Vector3 planet;    // hacia Saturno, que también la ilumina
    };
    void draw(Vector3 center, const Vector3 (&frame)[3], const Light& light, Vector3 eye, float time, float shown) const;

private:
    Mesh hull_{};
    ShaderMaterial paint_;
    float angle_ = 0.0f;
};

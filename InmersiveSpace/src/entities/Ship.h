#pragma once

#include "core/Input.h"
#include "raylib.h"
#include "systems/Gravity.h"

// Rotación con el frente en -Z: primero alabeo, luego pitch y al final yaw.
Quaternion orientationFrom(float yaw, float pitch, float roll);
// Gira el frente que dan yaw y pitch alrededor de un eje.
void turnHeading(float& yaw, float& pitch, Vector3 axis, float angle);

enum class FlightMode {
    Anchored,  // detenida: los motores la sostienen contra la gravedad
    Powered,   // el motor empuja y la gravedad desvía
    FreeFall   // motor apagado: solo gravedad e inercia
};

class Ship {
public:
    // pace: velocidad que da el motor, respecto a la normal. topSpeed: si va más rápido, avanza
    // en cámara lenta para no superarla; 0 es sin límite.
    void update(const InputState& input, const GravityField& gravity, float dt, float pace = 1.0f, float topSpeed = 0.0f);
    void shift(Vector3 offset);
    // Gira con el espacio que la rodea: posición, rumbo y velocidad.
    void carry(Vector3 center, Vector3 axis, float angle);
    // La coloca detenida mirando en esa dirección.
    void place(Vector3 position, float yaw, float pitch);
    // Rebota tras un choque; normal apunta hacia afuera del obstáculo.
    void bounce(Vector3 normal, float push);
    // Termina una caída sin saltos: sigue al ritmo al que se la veía avanzar.
    void settle(float pace);
    void loseDrift(float fraction);
    void loseThrust(float fraction);  // lo mismo con la velocidad del motor
    // Sin motor y a esa velocidad.
    void fall(Vector3 velocity);
    // Una fuerza que no viene de la gravedad del lugar.
    void push(Vector3 change);
    // Algo le impide avanzar contra normal más rápido que limit.
    void resist(Vector3 normal, float limit);
    // Contacto suave: se apoya en la superficie.
    void land(Vector3 normal);

    Vector3 position() const { return position_; }
    float yaw() const { return yaw_; }
    float pitch() const { return pitch_; }
    float speed() const { return speed_; }  // la del motor; velocity() incluye la gravedad
    Vector3 velocity() const { return velocity_; }
    FlightMode mode() const { return mode_; }
    float turbo() const;  // 0 a velocidad de crucero, 1 a máxima velocidad
    Vector3 enginePosition(int index) const;  // 0 izquierda, 1 derecha
    Quaternion orientation() const;
    Vector3 forward() const;

private:
    void resumeEngine(Vector3 ahead, float pace);
    Vector3 propulsion(float pace) const;

    FlightMode mode_ = FlightMode::Anchored;
    Vector3 position_{0.0f, 0.0f, 0.0f};
    Vector3 knock_{0.0f, 0.0f, 0.0f};  // impulso del choque, se disipa solo
    Vector3 drift_{0.0f, 0.0f, 0.0f};  // velocidad que no viene del motor
    Vector3 velocity_{0.0f, 0.0f, 0.0f};
    float yaw_ = 0.0f;
    float pitch_ = 0.0f;
    float roll_ = 0.0f;  // solo visual
    float speed_ = 0.0f;
    float strafe_ = 0.0f;
    float clock_ = 1.0f;  // ritmo del tiempo en el último cuadro; menos de 1 es cámara lenta
};

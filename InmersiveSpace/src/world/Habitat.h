#pragma once

#include <vector>

#include "core/ShaderMaterial.h"
#include "raylib.h"

// Cilindro habitable que gira sobre su eje (z), con un campo de béisbol. 1 unidad = 1 metro.
// Un lugar del suelo se da como en un plano desenrollado: x es el arco
// (la base del bateador está en 0), y la altura y z el eje.
namespace habitat {

inline constexpr float kRadius = 50.0f;
inline constexpr float kHalfLength = 75.0f;
inline constexpr float kTurnsPerMinute = 4.0f;
// Radianes por segundo. Negativo: el suelo va hacia -x, y lo lanzado hacia el campo vuela más.
inline constexpr float kSpin = -kTurnsPerMinute * 2.0f * PI / 60.0f;
inline constexpr float kEarthGravity = 9.80665f;

struct Axes {
    Vector3 around, up;  // el tercero es z
};
Axes axesAt(float arc);
Vector3 roll(Vector3 place);     // del plano al cilindro
Vector3 unroll(Vector3 point);   // y al revés
Vector3 turn(Vector3 v, double angle);  // alrededor del eje

// Lo que siente quien corre a esa velocidad a lo largo del arco, en veces la de la Tierra.
float gravity(float arcSpeed);

struct Touch {
    Vector3 normal{};  // arco, altura, eje
    float depth = 0.0f;
    bool ground = false;
};
// Choque de una esfera con el suelo, los extremos o lo construido.
bool touches(Vector3 place, float radius, Touch& touch);

}  // namespace habitat

// La malla y el dibujo del interior.
class Habitat {
public:
    Habitat();
    ~Habitat();
    Habitat(const Habitat&) = delete;
    Habitat& operator=(const Habitat&) = delete;

    void draw(Vector3 eye, double angle, float time) const;
    // Figura de quien lanza, de pie en ese lugar.
    void drawPerson(Vector3 place, float heading, double angle) const;

private:
    Mesh shell_{};
    Mesh person_{};
    ShaderMaterial paint_;
};

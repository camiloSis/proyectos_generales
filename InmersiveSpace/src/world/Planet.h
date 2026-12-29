#pragma once

#include <random>
#include <vector>

#include "raylib.h"
#include "world/BodyPainter.h"

struct Planet {
    Vector3 position{};
    float radius = 1.0f;
    float tilt = 0.0f;       // radianes
    float spin = 0.0f;       // radianes
    float spinSpeed = 0.0f;  // radianes por segundo
    Surface surface = Surface::Moon;
};

// Eje inclinado y giro alrededor de él.
Quaternion rotationOf(float tilt, float spin);

// Planetas alrededor de la nave. Al quedar lejos atrás, uno se convierte
// en otro distinto y reaparece por delante, fuera del alcance visible.
class PlanetField {
public:
    PlanetField(int count, float range, unsigned int seed, Vector3 sunDirection);

    void update(Vector3 center, float dt);
    void shift(Vector3 offset);
    void draw(const Camera3D& camera, const BodyPainter& painter) const;

    const std::vector<Planet>& planets() const { return planets_; }

private:
    void randomizeLook(Planet& planet);
    bool isFree(const Planet& candidate) const;

    std::vector<Planet> planets_;
    std::mt19937 rng_;
    Vector3 sunDirection_;
    float range_;
};

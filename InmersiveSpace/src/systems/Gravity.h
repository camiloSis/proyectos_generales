#pragma once

#include <vector>

#include "raylib.h"

// Cuerpo que atrae. mu es G·M en unidades del juego.
struct Attractor {
    Vector3 position{};
    float radius = 1.0f;
    float mu = 0.0f;
    bool hole = false;   // agujero negro sin rotación: potencial de Paczyński–Wiita
    float reach = 0.0f;  // 0: sin límite. Si no, la fuerza llega a cero a esa distancia
};

struct Pull {
    Vector3 acceleration{};       // total
    const Attractor* main = nullptr;  // el que más atrae
    float circularSpeed = 0.0f;   // para orbitar al principal a esta distancia
};

float gravityOf(const Attractor& body, float distance);
float circularSpeed(const Attractor& body, float distance);

// Suma de las atracciones de una escena. Se rehace en cada cuadro sin pedir memoria.
class GravityField {
public:
    explicit GravityField(int capacity) { bodies_.reserve(static_cast<std::size_t>(capacity)); }

    void clear();
    void add(const Attractor& body);
    // El cuerpo central se dibuja quieto aunque su compañera lo atraiga: se resta
    // esa aceleración para que las órbitas a su alrededor sean correctas.
    void holdStill(Vector3 center);

    Vector3 accelerationAt(Vector3 position) const;
    Pull pullAt(Vector3 position) const;
    // Mueve con pasos más finos cuanto más fuerte es la gravedad.
    // Devuelve verdadero, y se detiene ahí, si entra en un cuerpo.
    bool advance(Vector3& position, Vector3& velocity, float dt) const;

private:
    struct Sample {
        Vector3 acceleration;
        float timescale;  // segundos en que cambia mucho la atracción
        bool inside;
    };
    Sample sample(Vector3 position) const;

    std::vector<Attractor> bodies_;
    Vector3 frame_{};
};

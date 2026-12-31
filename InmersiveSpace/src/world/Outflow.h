#pragma once

#include <vector>

#include "raylib.h"

class BodyPainter;

// Materia que sale de un agujero blanco: la caída desde el reposo en el infinito, al revés. Sale
// del horizonte a la velocidad de la luz y la gravedad la frena: beta = sqrt(r_s / r).
class Outflow {
public:
    explicit Outflow(unsigned int seed);

    // unit: segundos que tarda la luz en recorrer un radio.
    void update(float dt, float unit);
    void draw(const BodyPainter& painter, Vector3 eye, Vector3 center, float radius) const;

private:
    // r^(3/2) sube a ritmo constante: se guarda eso, y así no se acumulan errores.
    struct Mote {
        Vector3 direction;
        float depth;
        float size;
    };
    std::vector<Mote> motes_;
    float risen_ = 0.0f;
};

#pragma once

#include <vector>

#include "raylib.h"

class BodyPainter;

// Zona en torno a un agujero negro que gira donde nada puede quedarse quieto respecto a las
// estrellas lejanas. Se dibuja como un diagrama, sin la curvatura de la luz: su borde, el horizonte y
// partículas que el espacio arrastra, más rápido cuanto más cerca.
class Ergosphere {
public:
    explicit Ergosphere(unsigned int seed);

    void toggle() { wanted_ = !wanted_; }
    bool wanted() const { return wanted_; }
    // unit: segundos que tarda la luz en recorrer M, medio radio de Schwarzschild.
    void update(float dt, float unit, float spin);
    // axis: el de giro. mass: M en unidades del juego.
    void draw(const BodyPainter& painter, Vector3 eye, Vector3 center, Vector3 axis, float mass) const;

private:
    struct Mote {
        float r;
        float angle;
        float rate;  // radianes por cada M de tiempo
    };
    std::vector<Mote> motes_;
    float spin_ = 0.0f;
    float turned_ = 0.0f;  // lo que ha girado la rejilla, al ritmo del ecuador
    float shown_ = 0.0f;
    bool wanted_ = false;
};

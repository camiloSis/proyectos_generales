#pragma once

#include <vector>

#include "raylib.h"

class BodyPainter;

// El espacio que cae a un agujero negro sin rotación, como una cascada (coordenadas de
// Painlevé-Gullstrand): cada punto baja a beta = sqrt(r_s / r) veces la velocidad de la luz, y en
// el horizonte la iguala. En estas coordenadas el espacio es plano: por eso se dibuja sin curvar.
class SpaceFlow {
public:
    explicit SpaceFlow(unsigned int seed);

    // En veces la velocidad de la luz; r en radios del horizonte.
    static float speed(float r);

    void toggle() { wanted_ = !wanted_; }
    bool wanted() const { return wanted_; }
    // unit: segundos que tarda la luz en recorrer un radio. ship: respecto al centro, en radios.
    void update(float dt, float unit, Vector3 ship);
    void draw(const BodyPainter& painter, Vector3 eye, Vector3 center, float radius) const;

private:
    // Todo cae igual: r^(3/2) baja a ritmo constante. Se guarda eso, y así no se acumulan errores.
    struct Mote {
        Vector3 direction;
        float depth;
    };
    void drawGrid(const BodyPainter& painter, Vector3 eye, Vector3 center, float radius) const;
    void drawHorizon(const BodyPainter& painter, Vector3 eye, Vector3 center, float radius) const;

    std::vector<Mote> motes_;
    std::vector<Vector3> near_;  // alrededor de la nave, respecto a ella y en unidades del lado
    Vector3 ship_{};
    float fallen_ = 0.0f;        // lo que ha bajado r^(3/2)
    float shown_ = 0.0f;
    bool wanted_ = false;
};

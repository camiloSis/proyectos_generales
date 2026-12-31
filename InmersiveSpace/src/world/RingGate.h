#pragma once

#include "core/ShaderMaterial.h"
#include "raylib.h"

class BodyPainter;

// Anillo singular de un agujero negro que gira: un círculo de radio a en su ecuador. Cruzar el disco
// que encierra lleva al otro lado de la solución de Kerr, el antiverso; volver a cruzarlo trae de vuelta.
class RingGate {
public:
    RingGate();
    ~RingGate();
    RingGate(const RingGate&) = delete;
    RingGate& operator=(const RingGate&) = delete;

    // axis: el de giro, unitario.
    void place(Vector3 center, Vector3 axis, float radius);
    float radius() const { return radius_; }
    // Muy pequeño no cabe la nave.
    bool open() const;

    // Si ese tramo atraviesa el disco.
    bool crossed(Vector3 from, Vector3 to) const;
    // Distancia mínima del tramo al anillo.
    float gap(Vector3 from, Vector3 to) const;

    // Fondo del antiverso, donde se vea. beyond: la cámara ya está allí. unit: radio del agujero.
    void drawBeyond(const Camera3D& view, Texture2D sky, bool beyond, float shown, float unit) const;
    void drawRing(const BodyPainter& painter, Vector3 eye, float shown, float time) const;

private:
    Mesh screen_{};
    ShaderMaterial material_;
    Vector3 center_{};
    Vector3 axis_{0.0f, 1.0f, 0.0f};
    float radius_ = 0.0f;
};

#pragma once

#include "raylib.h"

class Fonts;
class PhysicalFall;

// Diagrama de Penrose de un agujero negro sin rotación: la luz va siempre a 45 grados, y todo lo
// que puede pasarle a la nave queda dentro del cono que sale de ella.
class PenroseMap {
public:
    static constexpr float kWidth = 300.0f, kHeight = 260.0f;

    // fall: la caída que se dibuja; si no está activa, se marca como no disponible.
    static void draw(const Fonts& fonts, Vector2 corner, const PhysicalFall& fall);
};

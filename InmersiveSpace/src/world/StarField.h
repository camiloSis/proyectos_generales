#pragma once

#include <vector>

#include "raylib.h"

// Estrellas con posición 3D dentro de un cubo que acompaña a la nave.
// Las que quedan atrás reaparecen por el lado opuesto.
class StarField {
public:
    StarField(int count, float range, float baseSize, unsigned int seed);
    ~StarField();
    StarField(const StarField&) = delete;
    StarField& operator=(const StarField&) = delete;

    void update(Vector3 center);
    void shift(Vector3 offset);
    // streak alarga cada estrella en esa dirección (saltos y turbo).
    // lens: agujero negro que desvía su luz (centro y radio); w = 0 si no hay.
    void draw(const Camera3D& camera, Vector3 streak, float opacity, Vector4 lens) const;

private:
    struct Star {
        Vector3 position;
        float size;
        Color color;
    };

    std::vector<Star> stars_;
    Texture2D dot_{};
    float range_;
};

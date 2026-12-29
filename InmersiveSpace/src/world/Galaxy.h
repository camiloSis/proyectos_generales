#pragma once

#include <array>
#include <vector>

#include "raylib.h"

// Galaxias lejanas dibujadas como billboards. Guardan su posición relativa
// a la nave y solo sienten una parte de su movimiento.
class GalaxyField {
public:
    GalaxyField(int count, float range, unsigned int seed);
    ~GalaxyField();
    GalaxyField(const GalaxyField&) = delete;
    GalaxyField& operator=(const GalaxyField&) = delete;

    void update(Vector3 displacement);
    void draw(const Camera3D& camera) const;

private:
    static constexpr int kTextureCount = 4;

    struct Galaxy {
        Vector3 offset;
        Vector3 up;       // orientación fija en el espacio
        float radius;
        float flatness;   // 1 de frente, cerca de 0 de canto
        Color tint;
        int texture;
    };

    std::vector<Galaxy> galaxies_;
    std::array<Texture2D, kTextureCount> textures_{};
    float range_;
};

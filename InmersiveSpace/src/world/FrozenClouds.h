#pragma once

#include <vector>

#include "raylib.h"

class ShaderMaterial;
class Terrain;

// Nubes de hielo macizo, inmóviles en el aire. Como el terreno, dependen solo de la posición.
class FrozenClouds {
public:
    explicit FrozenClouds(unsigned int seed);
    ~FrozenClouds();
    FrozenClouds(const FrozenClouds&) = delete;
    FrozenClouds& operator=(const FrozenClouds&) = delete;

    // Rehace la lista de las que rodean a ese punto.
    void update(const Terrain& terrain, Vector3 center);
    // Si una esfera entra en una nube, la normal y el desplazamiento que la saca.
    bool touches(Vector3 position, float radius, Vector3& normal, Vector3& push) const;
    void draw(const ShaderMaterial& material) const;

private:
    struct Cloud {
        Vector3 center;
        Vector3 size;
        float turn;
        int shape;
    };
    static constexpr int kShapes = 4;
    float surface(Vector3 direction, int shape) const;  // radio en esa dirección
    Mesh makeShape(int shape) const;

    unsigned int seed_;
    Mesh shapes_[kShapes]{};
    std::vector<Cloud> clouds_;
};

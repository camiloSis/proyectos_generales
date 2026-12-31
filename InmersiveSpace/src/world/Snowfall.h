#pragma once

#include "core/ShaderMaterial.h"
#include "raylib.h"

// Copos en un cubo que acompaña a la cámara: el shader los mueve y los hace reaparecer.
class Snowfall {
public:
    Snowfall(int count, unsigned int seed);
    ~Snowfall();
    Snowfall(const Snowfall&) = delete;
    Snowfall& operator=(const Snowfall&) = delete;

    // wind: velocidad de la nieve. offset: lo que se desplazó el origen de coordenadas.
    void update(Vector3 wind, float dt);
    void shift(Vector3 offset) { drift_[0] += static_cast<double>(offset.x), drift_[1] += static_cast<double>(offset.y), drift_[2] += static_cast<double>(offset.z); }
    // velocity: de la cámara; alarga los copos en la dirección en que se los ve pasar.
    void draw(const Camera3D& view, Vector3 velocity) const;

private:
    Mesh flakes_{};
    ShaderMaterial material_;
    Vector3 wind_{};
    double drift_[3]{};  // acumulado del viento y del origen
};

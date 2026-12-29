#pragma once

#include "raylib.h"

// Fondo infinitamente lejano: nebulosas, polvo de estrellas y sol.
// Sigue a la cámara, por lo que nunca se desplaza.
struct SkyPalette {
    Vector3 cold, warm;  // nubes
    Vector3 band;        // franja de polvo
};

class Skybox {
public:
    Skybox(unsigned int seed, Vector3 sunDirection, const SkyPalette& palette);
    ~Skybox();
    Skybox(const Skybox&) = delete;
    Skybox& operator=(const Skybox&) = delete;

    void draw(const Camera3D& camera, bool showSun, float brightness) const;

private:
    Mesh cube_{};
    Material material_{};
    int sunLocation_ = -1;
    int brightnessLocation_ = -1;
    bool ready_ = false;
};

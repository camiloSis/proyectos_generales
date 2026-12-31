#pragma once

#include "raylib.h"

struct SkyPalette {
    Vector3 cold, warm;  // nubes
    Vector3 band;        // franja de la galaxia
};

// Fondo infinitamente lejano: estrellas, franja de la galaxia, nebulosas y sol.
// Se genera por código o sale de un panorama. Sigue a la cámara, por lo que nunca se desplaza.
class Skybox {
public:
    Skybox(unsigned int seed, Vector3 sunDirection, const SkyPalette& palette);
    // A partir de un panorama equirectangular, girado.
    Skybox(const Image& panorama, Quaternion turn);
    ~Skybox();
    Skybox(const Skybox&) = delete;
    Skybox& operator=(const Skybox&) = delete;

    void draw(const Camera3D& camera, bool showSun, float brightness) const;
    // Gira y tiñe el cielo; el sol no cambia. turn: del mundo al cielo.
    void setLook(Quaternion turn, Vector3 tint);

    bool ready() const { return ready_; }
    // Un panorama ya trae sus estrellas y galaxias.
    bool photo() const { return photo_; }
    // Cubemap; vacío si no se pudo generar.
    Texture2D texture() const { return ready_ ? material_.maps[MATERIAL_MAP_CUBEMAP].texture : Texture2D{}; }

private:
    void finish(Texture2D sky, Vector3 sunDirection);

    Mesh cube_{};
    Material material_{};
    int sunLocation_ = -1;
    int brightnessLocation_ = -1;
    bool ready_ = false;
    bool photo_ = false;
};

#pragma once

#include <vector>

#include "raylib.h"
#include "world/Destination.h"

// Fotos de nebulosas y galaxias pintadas sobre el cielo, infinitamente lejos.
class SkyPhotos {
public:
    SkyPhotos();
    ~SkyPhotos();
    SkyPhotos(const SkyPhotos&) = delete;
    SkyPhotos& operator=(const SkyPhotos&) = delete;

    // Reemplaza las anteriores. Las que falten se omiten.
    void load(const std::vector<PhotoSpec>& photos);
    void clear();
    void draw(const Camera3D& camera, float brightness) const;

private:
    struct Photo {
        Texture2D texture;
        Vector3 center, right, up;  // esquinas sobre la esfera del cielo
        float brightness;
    };
    std::vector<Photo> photos_;
    Shader shader_;
};

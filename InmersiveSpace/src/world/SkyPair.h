#pragma once

#include <memory>
#include <string>

#include "world/Destination.h"
#include "world/Skybox.h"

// Cielo a partir de un panorama de assets/textures. Si no se indica, falta o no es
// equirectangular, se genera por código. other: el del otro universo, con otros colores.
std::unique_ptr<Skybox> loadSky(const std::string& panorama, bool other);

// Los cielos de los dos universos. Solo ocupan memoria mientras existe.
class SkyPair {
public:
    explicit SkyPair(const PanoramaSpec& panoramas);

    const Skybox& home() const { return *home_; }
    const Skybox& other() const { return *other_; }

private:
    std::unique_ptr<Skybox> home_, other_;
};

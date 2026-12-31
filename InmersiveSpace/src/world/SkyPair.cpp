#include "world/SkyPair.h"

#include <cmath>
#include <future>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "raymath.h"

namespace {

constexpr SkyPalette kHomeColors{{28.0f, 48.0f, 105.0f}, {105.0f, 30.0f, 88.0f}, {58.0f, 50.0f, 56.0f}};
constexpr SkyPalette kOtherColors{{18.0f, 120.0f, 112.0f}, {165.0f, 96.0f, 26.0f}, {70.0f, 58.0f, 34.0f}};
constexpr float kOtherTilt = 0.9f;  // para distinguirlos de un vistazo

// Vacía si no hay panorama, falta el archivo o no sirve. No usa la GPU.
Image readPanorama(const std::string& name) {
    if (name.empty()) return {};
    const std::string file = assets::path("textures/" + name);
    if (!FileExists(file.c_str())) {
        TraceLog(LOG_WARNING, "RECURSOS: falta el panorama '%s', se usa el cielo generado", file.c_str());
        return {};
    }
    const Image image = LoadImage(file.c_str());
    if (image.data == nullptr) return {};  // raylib ya avisó
    if (std::fabs(static_cast<float>(image.width) / static_cast<float>(image.height) - 2.0f) <= 0.02f) return image;
    TraceLog(LOG_WARNING, "RECURSOS: '%s' no es equirectangular (2:1), se usa el cielo generado", file.c_str());
    UnloadImage(image);
    return {};
}

std::unique_ptr<Skybox> makeSky(const Image& panorama, bool other) {
    if (panorama.data != nullptr) {
        auto sky = std::make_unique<Skybox>(panorama, QuaternionFromAxisAngle({0.0f, 0.0f, 1.0f}, other ? kOtherTilt : 0.0f));
        UnloadImage(panorama);
        if (sky->ready()) return sky;
    }
    return std::make_unique<Skybox>(config::kSeed + (other ? 40 : 0), config::kSunDirection, other ? kOtherColors : kHomeColors);
}

}  // namespace

std::unique_ptr<Skybox> loadSky(const std::string& panorama, bool other) {
    return makeSky(readPanorama(panorama), other);
}

SkyPair::SkyPair(const PanoramaSpec& panoramas) {
    // Descomprimir es lo más lento: las dos imágenes a la vez.
    assets::path("");  // busca la carpeta antes de abrir el otro hilo
    std::future<Image> second = std::async(std::launch::async, readPanorama, panoramas.other);
    home_ = makeSky(readPanorama(panoramas.home), false);
    other_ = makeSky(second.get(), true);
}

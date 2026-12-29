#include "world/Skybox.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <future>
#include <random>
#include <vector>

#include "core/AssetManager.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/Noise.h"

namespace {

constexpr int kFaceSize = 512;
constexpr int kDustStars = 5000;

// Dirección que corresponde a un punto (s, t en [-1, 1]) de cada cara del cubemap.
Vector3 faceDirection(int face, float s, float t) {
    switch (face) {
        case 0: return Vector3Normalize({1.0f, -t, -s});
        case 1: return Vector3Normalize({-1.0f, -t, s});
        case 2: return Vector3Normalize({s, 1.0f, t});
        case 3: return Vector3Normalize({s, -1.0f, -t});
        case 4: return Vector3Normalize({s, -t, 1.0f});
        default: return Vector3Normalize({-s, -t, -1.0f});
    }
}

Vector3 nebulaColor(Vector3 d, unsigned int seed, const SkyPalette& palette) {
    const float warp = fractalNoise(d * 2.0f, 3, seed + 100);
    const Vector3 p = d * 2.6f + Vector3{warp, -warp, warp} * 1.4f;
    const float clouds = smoothRange(0.45f, 0.85f, fractalNoise(p, 5, seed));
    const float hue = smoothRange(0.35f, 0.65f, fractalNoise(d * 1.5f, 2, seed + 200));

    // Banda tipo Vía Láctea alrededor de un círculo máximo.
    const float height = Vector3DotProduct(d, Vector3Normalize({0.35f, 0.9f, 0.25f}));
    const float band = std::exp(-height * height * 14.0f);
    const float bandDust = band * smoothRange(0.25f, 0.8f, fractalNoise(p * 1.7f, 4, seed + 300));

    const Vector3 cloud = Vector3Lerp(palette.cold, palette.warm, hue);
    return Vector3{4.0f, 4.0f, 11.0f} + cloud * clouds + palette.band * bandDust;
}

Image generateSky(unsigned int seed, const SkyPalette& palette) {
    // Una cara por hilo: es lo más lento del arranque.
    std::array<std::future<std::vector<Vector3>>, 6> faces;
    for (int face = 0; face < 6; ++face) {
        faces[static_cast<std::size_t>(face)] = std::async(std::launch::async, [=] {
            std::vector<Vector3> colors;
            colors.reserve(kFaceSize * kFaceSize);
            for (int y = 0; y < kFaceSize; ++y) {
                for (int x = 0; x < kFaceSize; ++x) {
                    const float s = 2.0f * (static_cast<float>(x) + 0.5f) / kFaceSize - 1.0f;
                    const float t = 2.0f * (static_cast<float>(y) + 0.5f) / kFaceSize - 1.0f;
                    colors.push_back(nebulaColor(faceDirection(face, s, t), seed, palette));
                }
            }
            return colors;
        });
    }
    Image image = GenImageColor(kFaceSize, kFaceSize * 6, BLACK);
    Color* pixels = static_cast<Color*>(image.data);
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> dither(0.0f, 1.0f);  // evita bandas en los degradados

    for (int face = 0; face < 6; ++face) {
        const std::vector<Vector3> colors = faces[static_cast<std::size_t>(face)].get();
        for (int y = 0; y < kFaceSize; ++y) {
            for (int x = 0; x < kFaceSize; ++x) {
                const Vector3 c = colors[static_cast<std::size_t>(y * kFaceSize + x)];
                const float noise = dither(rng);
                const auto channel = [noise](float v) {
                    return static_cast<unsigned char>(std::clamp(v + noise, 0.0f, 255.0f));
                };
                pixels[(face * kFaceSize + y) * kFaceSize + x] = {channel(c.x), channel(c.y), channel(c.z), 255};
            }
        }
    }

    std::uniform_int_distribution<int> anyPixel(0, kFaceSize * kFaceSize * 6 - 1);
    std::uniform_int_distribution<int> glow(35, 150);
    for (int i = 0; i < kDustStars; ++i) {
        Color& pixel = pixels[anyPixel(rng)];
        const int light = glow(rng);
        const auto add = [light](unsigned char v) { return static_cast<unsigned char>(std::min(v + light, 255)); };
        pixel = {add(pixel.r), add(pixel.g), add(pixel.b), 255};
    }
    return image;
}

}  // namespace

Skybox::Skybox(unsigned int seed, Vector3 sunDirection, const SkyPalette& palette) {
    cube_ = GenMeshCube(100.0f, 100.0f, 100.0f);
    material_ = LoadMaterialDefault();
    ready_ = assets::loadShader(material_, "skybox", "skybox");
    if (!ready_) return;  // queda el color de fondo

    const Image image = generateSky(seed, palette);
    SetMaterialTexture(&material_, MATERIAL_MAP_CUBEMAP, LoadTextureCubemap(image, CUBEMAP_LAYOUT_LINE_VERTICAL));
    UnloadImage(image);

    material_.shader.locs[SHADER_LOC_MAP_CUBEMAP] = GetShaderLocation(material_.shader, "sky");
    const Vector3 sun = Vector3Normalize(sunDirection);
    SetShaderValue(material_.shader, GetShaderLocation(material_.shader, "sunDirection"), &sun, SHADER_UNIFORM_VEC3);
    sunLocation_ = GetShaderLocation(material_.shader, "sunStrength");
    brightnessLocation_ = GetShaderLocation(material_.shader, "brightness");
}

Skybox::~Skybox() {
    UnloadMaterial(material_);  // también libera su shader y su cubemap
    UnloadMesh(cube_);
}

void Skybox::draw(const Camera3D& camera, bool showSun, float brightness) const {
    if (!ready_) return;
    const float strength = showSun ? 1.0f : 0.0f;
    SetShaderValue(material_.shader, sunLocation_, &strength, SHADER_UNIFORM_FLOAT);
    SetShaderValue(material_.shader, brightnessLocation_, &brightness, SHADER_UNIFORM_FLOAT);
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlDisableDepthMask();
    DrawMesh(cube_, material_, MatrixTranslate(camera.position.x, camera.position.y, camera.position.z));
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}

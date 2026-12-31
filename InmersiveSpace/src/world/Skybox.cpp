#include "world/Skybox.h"

#include <cstring>
#include <vector>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"

namespace {

constexpr int kFaceSize = 1024;

RenderTexture2D loadTarget(int size, int format) {
    RenderTexture2D target{};
    target.id = rlLoadFramebuffer();
    target.texture = {rlLoadTexture(nullptr, size, size, format, 1), size, size, 1, format};
    rlFramebufferAttach(target.id, target.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    return target;
}

// Dibuja las seis caras en la GPU, con sus reducciones: así las estrellas no parpadean
// donde el cielo se ve comprimido. source: imagen de la que lee el shader, si usa alguna.
Texture2D paintCubemap(Shader shader, const Texture2D* source, int format) {
    // raylib espera los datos por nivel y, dentro de cada uno, por cara.
    std::vector<RenderTexture2D> chain;
    std::vector<std::size_t> starts;
    std::size_t total = 0;
    const auto bytes = [format](int size) { return static_cast<std::size_t>(GetPixelDataSize(size, size, format)); };
    for (int size = kFaceSize; size >= 1; size /= 2) {
        chain.push_back(loadTarget(size, format));
        starts.push_back(total);
        total += 6 * bytes(size);
    }
    std::vector<unsigned char> data(total);

    const auto setInt = [&](const char* name, int value) {
        SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_INT);
    };
    const float side = static_cast<float>(kFaceSize);
    SetShaderValue(shader, GetShaderLocation(shader, "size"), &side, SHADER_UNIFORM_FLOAT);

    for (int face = 0; face < 6; ++face) {
        setInt("face", face);
        for (std::size_t level = 0; level < chain.size(); ++level) {
            const int size = chain[level].texture.width;
            setInt("level", static_cast<int>(level));
            BeginTextureMode(chain[level]);
            rlDisableColorBlend();
            BeginShaderMode(shader);
            const Texture2D* input = level > 0 ? &chain[level - 1].texture : source;
            if (input != nullptr) {
                DrawTexturePro(*input, {0.0f, 0.0f, static_cast<float>(input->width), static_cast<float>(input->height)},
                               {0.0f, 0.0f, static_cast<float>(size), static_cast<float>(size)}, {0.0f, 0.0f}, 0.0f, WHITE);
            } else {
                DrawRectangle(0, 0, size, size, WHITE);
            }
            EndShaderMode();
            rlEnableColorBlend();
            EndTextureMode();
            void* pixels = rlReadTexturePixels(chain[level].texture.id, size, size, format);
            if (pixels == nullptr) continue;
            std::memcpy(data.data() + starts[level] + static_cast<std::size_t>(face) * bytes(size), pixels, bytes(size));
            MemFree(pixels);
        }
    }
    const int levels = static_cast<int>(chain.size());
    for (const RenderTexture2D& target : chain) UnloadRenderTexture(target);
    return {rlLoadTextureCubemap(data.data(), kFaceSize, format, levels), kFaceSize, kFaceSize, levels, format};
}

Texture2D generateSky(unsigned int seed, const SkyPalette& palette) {
    const Shader shader = assets::loadShader("", "skygen");
    if (shader.id == rlGetShaderIdDefault()) return {};
    const auto setColor = [&](const char* name, Vector3 value) {
        const Vector3 color = value / 255.0f;
        SetShaderValue(shader, GetShaderLocation(shader, name), &color, SHADER_UNIFORM_VEC3);
    };
    const int number = static_cast<int>(seed);
    SetShaderValue(shader, GetShaderLocation(shader, "seed"), &number, SHADER_UNIFORM_INT);
    setColor("cold", palette.cold);
    setColor("warm", palette.warm);
    setColor("band", palette.band);
    // En coma flotante, para guardar brillos mayores que el blanco.
    const Texture2D sky = paintCubemap(shader, nullptr, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    UnloadShader(shader);
    return sky;
}

Texture2D convertPanorama(const Image& panorama, Quaternion turn) {
    const Shader shader = assets::loadShader("", "skypano");
    if (shader.id == rlGetShaderIdDefault()) return {};
    const Texture2D image = LoadTextureFromImage(panorama);
    Texture2D sky{};
    if (image.id != 0) {
        // Da la vuelta de izquierda a derecha, pero no de un polo al otro.
        SetTextureFilter(image, TEXTURE_FILTER_BILINEAR);
        rlTextureParameters(image.id, RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_REPEAT);
        rlTextureParameters(image.id, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_CLAMP);
        SetShaderValue(shader, GetShaderLocation(shader, "turn"), &turn, SHADER_UNIFORM_VEC4);
        sky = paintCubemap(shader, &image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        UnloadTexture(image);
    }
    UnloadShader(shader);
    return sky;
}

}  // namespace

Skybox::Skybox(unsigned int seed, Vector3 sunDirection, const SkyPalette& palette) {
    finish(generateSky(seed, palette), sunDirection);
}

Skybox::Skybox(const Image& panorama, Quaternion turn) : photo_(true) {
    finish(convertPanorama(panorama, turn), config::kSunDirection);
}

void Skybox::finish(Texture2D sky, Vector3 sunDirection) {
    cube_ = GenMeshCube(100.0f, 100.0f, 100.0f);
    material_ = LoadMaterialDefault();
    if (sky.id == 0) return;  // queda el color de fondo
    SetMaterialTexture(&material_, MATERIAL_MAP_CUBEMAP, sky);
    ready_ = assets::loadShader(material_, "skybox", "skybox");
    if (!ready_) return;

    material_.shader.locs[SHADER_LOC_MAP_CUBEMAP] = GetShaderLocation(material_.shader, "sky");
    const Vector3 sun = Vector3Normalize(sunDirection);
    SetShaderValue(material_.shader, GetShaderLocation(material_.shader, "sunDirection"), &sun, SHADER_UNIFORM_VEC3);
    sunLocation_ = GetShaderLocation(material_.shader, "sunStrength");
    brightnessLocation_ = GetShaderLocation(material_.shader, "brightness");
    setLook(QuaternionIdentity(), {1.0f, 1.0f, 1.0f});
}

Skybox::~Skybox() {
    UnloadMaterial(material_);  // también libera su shader y su cubemap
    UnloadMesh(cube_);
}

void Skybox::setLook(Quaternion turn, Vector3 tint) {
    if (!ready_) return;
    SetShaderValue(material_.shader, GetShaderLocation(material_.shader, "turn"), &turn, SHADER_UNIFORM_VEC4);
    SetShaderValue(material_.shader, GetShaderLocation(material_.shader, "tint"), &tint, SHADER_UNIFORM_VEC3);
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

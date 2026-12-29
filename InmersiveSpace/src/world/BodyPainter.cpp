#include "world/BodyPainter.h"

#include <algorithm>
#include <cmath>
#include <future>

#include "core/AssetManager.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/Noise.h"

namespace {

constexpr int kTextureWidth = 512;
constexpr int kTextureHeight = 256;
constexpr float kAtmosphereThickness = 0.07f;

Color blend(Color a, Color b, float t) {
    return ColorLerp(a, b, std::clamp(t, 0.0f, 1.0f));
}

Color oceanWorld(Vector3 d, unsigned int seed) {
    const float land = fractalNoise(d * 2.2f, 6, seed);
    Color color = land < 0.52f
                      ? blend({8, 28, 80, 255}, {30, 95, 150, 255}, (land - 0.3f) / 0.22f)
                      : blend({50, 110, 50, 255}, {140, 120, 80, 255}, (land - 0.52f) / 0.2f);
    color = blend(color, {240, 245, 250, 255}, smoothRange(0.78f, 0.9f, std::fabs(d.y) + (land - 0.5f) * 0.4f));
    return blend(color, WHITE, 0.85f * smoothRange(0.52f, 0.72f, fractalNoise(d * 3.5f, 5, seed + 50)));
}

Color rockWorld(Vector3 d, unsigned int seed, Color low, Color high) {
    const float relief = fractalNoise(d * 3.0f, 6, seed);
    const float stains = fractalNoise(d * 9.0f, 3, seed + 50);
    return blend(low, high, smoothRange(0.3f, 0.7f, relief * 0.75f + stains * 0.25f));
}

Color gasWorld(Vector3 d, unsigned int seed, Color a, Color b, Color c) {
    const float turbulence = fractalNoise({d.x * 2.5f, d.y * 6.0f, d.z * 2.5f}, 5, seed) - 0.5f;
    const float bands = 0.5f + 0.5f * std::sin(d.y * 19.0f + turbulence * 5.0f);
    const float fine = 0.5f + 0.5f * std::sin(d.y * 47.0f + turbulence * 9.0f);
    return blend(blend(a, b, bands), c, fine * 0.45f);
}

Color lavaWorld(Vector3 d, unsigned int seed) {
    const float crust = fractalNoise(d * 3.0f, 5, seed);
    const float crack = 1.0f - std::fabs(2.0f * fractalNoise(d * 4.0f, 5, seed + 50) - 1.0f);
    const Color rock = blend({28, 22, 24, 255}, {85, 65, 60, 255}, crust);
    return blend(rock, {255, 120, 25, 255}, smoothRange(0.88f, 0.98f, crack));
}

Color venusWorld(Vector3 d, unsigned int seed) {
    const float warp = fractalNoise(d * 2.0f, 3, seed + 9);
    const float clouds = fractalNoise({d.x * 2.0f + warp, d.y * 5.0f + warp * 2.0f, d.z * 2.0f}, 5, seed);
    return blend({196, 150, 88, 255}, {246, 226, 178, 255}, smoothRange(0.3f, 0.7f, clouds));
}

Color marsWorld(Vector3 d, unsigned int seed) {
    const Color ground = rockWorld(d, seed, {112, 52, 34, 255}, {214, 126, 78, 255});
    const float dark = smoothRange(0.52f, 0.66f, fractalNoise(d * 1.8f, 4, seed + 77));
    const Color color = blend(ground, {82, 46, 40, 255}, dark * 0.6f);
    const float edge = fractalNoise(d * 6.0f, 3, seed + 31) * 0.05f;
    return blend(color, {244, 240, 236, 255}, smoothRange(0.92f, 0.95f, std::fabs(d.y) + edge - 0.02f));
}

Color jupiterWorld(Vector3 d, unsigned int seed) {
    Color color = gasWorld(d, seed, {176, 122, 84, 255}, {236, 218, 188, 255}, {206, 164, 122, 255});
    // Gran Mancha Roja, al sur del ecuador.
    const float longitude = std::atan2(d.z, d.x);
    const float x = (longitude - 0.8f) / 0.30f;
    const float y = (d.y + 0.37f) / 0.115f;
    const float spot = std::sqrt(x * x + y * y);
    color = blend(color, {238, 222, 198, 255}, 0.8f * (1.0f - smoothRange(1.0f, 1.5f, spot)));
    return blend(color, {192, 84, 54, 255}, 1.0f - smoothRange(0.7f, 1.05f, spot));
}

Color softBands(Vector3 d, unsigned int seed, Color a, Color b, float strength) {
    const float turbulence = fractalNoise({d.x * 1.5f, d.y * 8.0f, d.z * 1.5f}, 4, seed) - 0.5f;
    const float bands = 0.5f + 0.5f * std::sin(d.y * 24.0f + turbulence * 1.6f);
    return blend(a, b, 0.5f + (bands - 0.5f) * strength + turbulence * 0.25f);
}

Color neptuneWorld(Vector3 d, unsigned int seed) {
    const Color color = softBands(d, seed, {32, 62, 160, 255}, {74, 124, 218, 255}, 0.7f);
    const float streaks = fractalNoise({d.x * 2.0f, d.y * 22.0f, d.z * 2.0f}, 4, seed + 21);
    return blend(color, {235, 242, 255, 255}, 0.7f * smoothRange(0.66f, 0.78f, streaks));
}

Color surfaceColor(Surface surface, Vector3 d, unsigned int seed) {
    switch (surface) {
        case Surface::Ocean: return oceanWorld(d, seed);
        case Surface::Desert: return rockWorld(d, seed, {105, 48, 28, 255}, {220, 145, 90, 255});
        case Surface::Moon: return rockWorld(d, seed, {70, 70, 78, 255}, {185, 180, 172, 255});
        case Surface::Ice: return rockWorld(d, seed, {95, 150, 190, 255}, {235, 246, 255, 255});
        case Surface::WarmGas: return gasWorld(d, seed, {200, 160, 115, 255}, {240, 220, 185, 255}, {150, 90, 60, 255});
        case Surface::BlueGas: return gasWorld(d, seed, {40, 85, 170, 255}, {90, 160, 220, 255}, {190, 220, 245, 255});
        case Surface::Lava: return lavaWorld(d, seed);
        case Surface::Venus: return venusWorld(d, seed);
        case Surface::Mars: return marsWorld(d, seed);
        case Surface::Jupiter: return jupiterWorld(d, seed);
        case Surface::Saturn: return softBands(d, seed, {196, 164, 112, 255}, {242, 224, 180, 255}, 0.8f);
        case Surface::Uranus: return softBands(d, seed, {150, 208, 214, 255}, {182, 228, 230, 255}, 0.3f);
        case Surface::Neptune: return neptuneWorld(d, seed);
        case Surface::Count: break;
    }
    return GRAY;
}

// Color e intensidad de la atmósfera de cada superficie.
Vector4 atmosphereOf(Surface surface) {
    switch (surface) {
        case Surface::Ocean: return {0.35f, 0.62f, 1.0f, 0.85f};
        case Surface::Desert: return {0.95f, 0.65f, 0.42f, 0.35f};
        case Surface::Ice: return {0.70f, 0.88f, 1.0f, 0.40f};
        case Surface::WarmGas: return {1.0f, 0.85f, 0.65f, 0.45f};
        case Surface::BlueGas: return {0.45f, 0.70f, 1.0f, 0.60f};
        case Surface::Lava: return {1.0f, 0.35f, 0.15f, 0.40f};
        case Surface::Venus: return {1.0f, 0.90f, 0.62f, 0.80f};
        case Surface::Mars: return {0.95f, 0.62f, 0.45f, 0.30f};
        case Surface::Jupiter: return {1.0f, 0.86f, 0.70f, 0.40f};
        case Surface::Saturn: return {1.0f, 0.92f, 0.70f, 0.40f};
        case Surface::Uranus: return {0.70f, 0.95f, 1.0f, 0.55f};
        case Surface::Neptune: return {0.40f, 0.60f, 1.0f, 0.60f};
        default: return {0.0f, 0.0f, 0.0f, 0.0f};  // sin aire
    }
}

Vector3 sphereDirection(float u, float v) {
    const float longitude = u * 2.0f * PI;
    const float latitude = (0.5f - v) * PI;
    return {std::cos(latitude) * std::cos(longitude), std::sin(latitude), -std::cos(latitude) * std::sin(longitude)};
}

Image generateImage(Surface surface, unsigned int seed) {
    Image image = GenImageColor(kTextureWidth, kTextureHeight, BLACK);
    Color* pixels = static_cast<Color*>(image.data);
    for (int y = 0; y < kTextureHeight; ++y) {
        for (int x = 0; x < kTextureWidth; ++x) {
            const float u = (static_cast<float>(x) + 0.5f) / kTextureWidth;
            const float v = (static_cast<float>(y) + 0.5f) / kTextureHeight;
            pixels[y * kTextureWidth + x] = surfaceColor(surface, sphereDirection(u, v), seed);
        }
    }
    return image;
}

// Esfera propia para que las UV coincidan con sphereDirection y no haya costura.
Mesh generateSphere(int rings, int slices) {
    Mesh mesh{};
    mesh.vertexCount = (rings + 1) * (slices + 1);
    mesh.triangleCount = rings * slices * 2;
    const auto vertexCount = static_cast<unsigned int>(mesh.vertexCount);
    mesh.vertices = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));
    mesh.texcoords = static_cast<float*>(MemAlloc(vertexCount * 2 * sizeof(float)));
    mesh.indices = static_cast<unsigned short*>(
        MemAlloc(static_cast<unsigned int>(mesh.triangleCount) * 3 * sizeof(unsigned short)));

    int vertex = 0;
    for (int ring = 0; ring <= rings; ++ring) {
        for (int slice = 0; slice <= slices; ++slice, ++vertex) {
            const float u = static_cast<float>(slice) / static_cast<float>(slices);
            const float v = static_cast<float>(ring) / static_cast<float>(rings);
            const Vector3 d = sphereDirection(u, v);
            const float xyz[] = {d.x, d.y, d.z};
            std::copy_n(xyz, 3, mesh.vertices + vertex * 3);
            std::copy_n(xyz, 3, mesh.normals + vertex * 3);
            mesh.texcoords[vertex * 2] = u;
            mesh.texcoords[vertex * 2 + 1] = v;
        }
    }
    int index = 0;
    for (int ring = 0; ring < rings; ++ring) {
        for (int slice = 0; slice < slices; ++slice) {
            const int a = ring * (slices + 1) + slice;
            const int b = a + slices + 1;
            for (const int i : {a, b, a + 1, a + 1, b, b + 1}) {
                mesh.indices[index++] = static_cast<unsigned short>(i);
            }
        }
    }
    UploadMesh(&mesh, false);
    return mesh;
}

Matrix placed(Vector3 position, Quaternion rotation, float scale) {
    return MatrixMultiply(MatrixMultiply(MatrixScale(scale, scale, scale), QuaternionToMatrix(rotation)),
                          MatrixTranslate(position.x, position.y, position.z));
}

}  // namespace

BodyPainter::BodyPainter(unsigned int seed)
    : sphere_(generateSphere(48, 96)),
      plane_(GenMeshPlane(2.0f, 2.0f, 1, 1)),
      planet_("body", "planet"),
      atmosphere_("body", "atmosphere"),
      star_("body", "star"),
      disc_("body", "disc"),
      plain_("body", "plain") {
    // Las imágenes se calculan en paralelo; solo este hilo habla con la GPU.
    std::array<std::future<Image>, static_cast<std::size_t>(Surface::Count)> images;
    for (std::size_t i = 0; i < images.size(); ++i) {
        images[i] = std::async(std::launch::async, generateImage, static_cast<Surface>(i),
                               seed + static_cast<unsigned int>(i) * 1000);
    }
    for (std::size_t i = 0; i < images.size(); ++i) {
        const Image image = images[i].get();
        textures_[i] = LoadTextureFromImage(image);
        UnloadImage(image);
        GenTextureMipmaps(&textures_[i]);
        SetTextureFilter(textures_[i], TEXTURE_FILTER_TRILINEAR);
    }

    beam_ = assets::loadShader("", "beam");
    beamTime_ = GetShaderLocation(beam_, "time");
}

BodyPainter::~BodyPainter() {
    UnloadShader(beam_);
    for (const Texture2D& texture : textures_) UnloadTexture(texture);
    UnloadMesh(plane_);
    UnloadMesh(sphere_);
}

void BodyPainter::begin(const Camera3D& camera, float time) {
    eye_ = camera.position;
    time_ = time;
    for (const ShaderMaterial* material : {&planet_, &atmosphere_, &star_, &disc_}) {
        material->set("viewPosition", eye_);
        material->set("time", time);
    }
    if (beamTime_ >= 0) SetShaderValue(beam_, beamTime_, &time_, SHADER_UNIFORM_FLOAT);
}

void BodyPainter::planet(Vector3 position, float radius, Quaternion rotation, Surface surface, Vector3 sunDirection,
                         float opacity) const {
    planet_.setTexture(textures_[static_cast<std::size_t>(surface)]);
    planet_.setColor(Fade(WHITE, opacity));
    planet_.set("sunDirection", sunDirection);
    planet_.set("atmosphere", atmosphereOf(surface));
    planet_.set("emission", surface == Surface::Lava ? 1.6f : 0.0f);
    planet_.draw(sphere_, placed(position, rotation, radius));
}

void BodyPainter::atmosphere(Vector3 position, float radius, Surface surface, Vector3 sunDirection,
                             float opacity) const {
    Vector4 air = atmosphereOf(surface);
    if (!atmosphere_.ready() || air.w <= 0.0f) return;
    air.w *= opacity;
    atmosphere_.set("center", position);
    atmosphere_.set("sunDirection", sunDirection);
    atmosphere_.set("radius", radius);
    atmosphere_.set("thickness", kAtmosphereThickness);
    atmosphere_.set("atmosphere", air);
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    // Un poco más grande: la malla es un poliedro y no llega al radio exacto.
    atmosphere_.draw(sphere_, placed(position, QuaternionIdentity(), radius * (1.01f + kAtmosphereThickness)));
    rlEnableDepthMask();
    EndBlendMode();
}

void BodyPainter::star(Vector3 position, float radius, float spin, Color color, float cells, float activity) const {
    star_.setColor(color);
    star_.set("cells", cells);
    star_.set("activity", activity);
    star_.draw(sphere_, placed(position, QuaternionFromAxisAngle({0.0f, 1.0f, 0.0f}, spin), radius));
}

void BodyPainter::sphere(Vector3 position, float radius, Color color) const {
    plain_.setColor(color);
    plain_.draw(sphere_, placed(position, QuaternionIdentity(), radius));
}

void BodyPainter::disc(Vector3 position, Quaternion tilt, float inner, float outer, Color color, int mode) const {
    if (!disc_.ready()) return;
    disc_.setColor(color);
    disc_.set("center", position);
    disc_.set("inner", inner / outer);
    disc_.set("outer", outer);
    disc_.set("mode", mode);
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    disc_.draw(plane_, placed(position, tilt, outer));
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

void BodyPainter::planetRings(Vector3 position, Quaternion tilt, float planetRadius, Color color,
                              Vector3 sunDirection) const {
    disc_.set("sunDirection", sunDirection);
    disc(position, tilt, planetRadius * 1.24f, planetRadius * 2.27f, color, 0);
}

void BodyPainter::pulsarWind(Vector3 position, Quaternion tilt, float inner, float outer, Color color) const {
    BeginBlendMode(BLEND_ADDITIVE);
    disc(position, tilt, inner, outer, color, 1);
    EndBlendMode();
}

void BodyPainter::beginBeams() const {
    BeginBlendMode(BLEND_ADDITIVE);
    BeginShaderMode(beam_);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    rlSetTexture(rlGetTextureIdDefault());
    rlBegin(RL_QUADS);
}

void BodyPainter::beam(Vector3 start, Vector3 direction, float length, float widthStart, float widthEnd, Color color,
                       int knots) const {
    // Por tramos: con anchos distintos, un solo cuadrilátero deformaría el dibujo.
    constexpr int kSegments = 12;
    const Vector3 cross = Vector3CrossProduct(direction, eye_ - start);
    if (Vector3Length(cross) < 0.001f) return;
    const Vector3 side = Vector3Normalize(cross);
    const auto vertex = [&](float t, float s) {
        const Vector3 p = start + direction * (length * t) + side * (Lerp(widthStart, widthEnd, t) * s);
        rlColor4ub(color.r, color.g, color.b, color.a);
        rlTexCoord2f(0.5f + 0.5f * s, static_cast<float>(knots) + t * 0.998f);
        rlVertex3f(p.x, p.y, p.z);
    };
    for (int i = 0; i < kSegments; ++i) {
        const float t0 = static_cast<float>(i) / kSegments;
        const float t1 = static_cast<float>(i + 1) / kSegments;
        vertex(t0, -1.0f);
        vertex(t0, 1.0f);
        vertex(t1, 1.0f);
        vertex(t1, -1.0f);
    }
}

void BodyPainter::line(Vector3 start, Vector3 end, float halfWidth, Color color) const {
    const Vector3 cross = Vector3CrossProduct(end - start, eye_ - start);
    if (Vector3Length(cross) < 0.001f) return;
    // Ancho mínimo en pantalla para que no se corte a lo lejos.
    const float width = std::max(halfWidth, Vector3Distance(eye_, start) * 0.0011f);
    const Vector3 side = Vector3Normalize(cross) * width;
    const Vector3 corners[] = {start - side, start + side, end + side, end - side};
    const float across[] = {0.0f, 1.0f, 1.0f, 0.0f};
    for (int i = 0; i < 4; ++i) {
        rlColor4ub(color.r, color.g, color.b, color.a);
        rlTexCoord2f(across[i], 0.0f);
        rlVertex3f(corners[i].x, corners[i].y, corners[i].z);
    }
}

void BodyPainter::endBeams() const {
    rlEnd();
    rlSetTexture(0);
    EndShaderMode();
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

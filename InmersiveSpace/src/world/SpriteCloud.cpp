#include "world/SpriteCloud.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"
#include "rlgl.h"
#include "world/Noise.h"

namespace {

constexpr int kCell = 128;
constexpr int kColumns = 3;
constexpr int kRows = 2;
constexpr float kMinAngularSize = 0.0022f;  // para que no parpadeen a lo lejos

struct Axes {
    Vector3 forward, right, up;
};

float shapeAlpha(int shape, float x, float y) {
    const float r = std::sqrt(x * x + y * y);
    const float soft = std::max(1.0f - r, 0.0f);
    if (shape == static_cast<int>(SpriteShape::Soft)) return soft * soft;
    if (shape == static_cast<int>(SpriteShape::Corona)) {
        // Rayos de distinto largo que salen del borde de la estrella.
        const float angle = std::atan2(y, x);
        const float rays = fractalNoise({std::cos(angle) * 4.0f, std::sin(angle) * 4.0f, 2.0f}, 4, 77);
        return std::pow(soft, 2.0f) * (0.35f + 1.3f * smoothRange(0.3f, 0.75f, rays));
    }
    // Jirones: ruido deformado por más ruido.
    const auto seed = static_cast<unsigned int>(shape) * 31;
    const float warp = fractalNoise({x * 1.6f, y * 1.6f, 4.0f}, 3, seed);
    const float gas = fractalNoise({x * 2.2f + warp * 2.0f, y * 2.2f - warp * 2.0f, 1.0f}, 5, seed + 9);
    return std::pow(soft, 1.2f) * smoothRange(0.32f, 0.78f, gas) * 1.5f;
}

void emitQuad(Vector3 center, const Axes& axes, float size, float cosine, float sine, Color color, SpriteShape shape) {
    const Vector3 r = (axes.right * cosine + axes.up * sine) * size;
    const Vector3 u = (axes.up * cosine - axes.right * sine) * size;
    const Vector3 a = center - r - u, b = center + r - u, c = center + r + u, d = center - r + u;
    const int index = static_cast<int>(shape);
    const float u0 = static_cast<float>(index % kColumns) / kColumns, u1 = u0 + 1.0f / kColumns;
    const float v0 = static_cast<float>(index / kColumns) / kRows, v1 = v0 + 1.0f / kRows;
    rlColor4ub(color.r, color.g, color.b, color.a);
    rlTexCoord2f(u0, v1);
    rlVertex3f(a.x, a.y, a.z);
    rlTexCoord2f(u1, v1);
    rlVertex3f(b.x, b.y, b.z);
    rlTexCoord2f(u1, v0);
    rlVertex3f(c.x, c.y, c.z);
    rlTexCoord2f(u0, v0);
    rlVertex3f(d.x, d.y, d.z);
}

}  // namespace

SpriteCloud::SpriteCloud() {
    Image image = GenImageColor(kCell * kColumns, kCell * kRows, BLANK);
    Color* pixels = static_cast<Color*>(image.data);
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            const float px = 2.0f * (static_cast<float>(x % kCell) + 0.5f) / kCell - 1.0f;
            const float py = 2.0f * (static_cast<float>(y % kCell) + 0.5f) / kCell - 1.0f;
            // El margen evita que las celdas se mezclen en los mipmaps.
            const float alpha = shapeAlpha(x / kCell + kColumns * (y / kCell), px * 1.08f, py * 1.08f);
            pixels[y * image.width + x] = {255, 255, 255,
                                           static_cast<unsigned char>(255.0f * std::clamp(alpha, 0.0f, 1.0f))};
        }
    }
    atlas_ = LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&atlas_);
    SetTextureFilter(atlas_, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(atlas_, TEXTURE_WRAP_CLAMP);
}

SpriteCloud::~SpriteCloud() {
    UnloadTexture(atlas_);
}

void SpriteCloud::clear() {
    for (std::vector<Sprite>& layer : layers_) layer.clear();
}

void SpriteCloud::add(Vector3 position, float size, Color color, SpriteShape shape, float rotation, Layer layer) {
    layers_[static_cast<int>(layer)].push_back({position, size, std::cos(rotation), std::sin(rotation), color, shape});
}

void SpriteCloud::draw(const Camera3D& camera, Vector3 center) const {
    Axes axes{};
    axes.forward = Vector3Normalize(camera.target - camera.position);
    axes.right = Vector3Normalize(Vector3CrossProduct(axes.forward, camera.up));
    axes.up = Vector3CrossProduct(axes.right, axes.forward);

    for (int layer = 0; layer < 3; ++layer) {
        if (layers_[layer].empty()) continue;
        BeginBlendMode(layer == static_cast<int>(Layer::Dust) ? BLEND_ALPHA : BLEND_ADDITIVE);
        rlDisableDepthMask();
        rlSetTexture(atlas_.id);
        rlBegin(RL_QUADS);
        for (const Sprite& sprite : layers_[layer]) {
            const Vector3 position = center + sprite.position;
            const float depth = Vector3DotProduct(position - camera.position, axes.forward);
            if (depth < 1.0f) continue;
            // Al atravesar una mancha se desvanece: no tapa la vista ni cuesta de dibujar.
            const float nearFade = std::clamp((depth - sprite.size * 0.4f) / sprite.size, 0.0f, 1.0f);
            if (nearFade <= 0.0f) continue;
            Color color = sprite.color;
            color.a = static_cast<unsigned char>(static_cast<float>(color.a) * nearFade);
            emitQuad(position, axes, std::max(sprite.size, depth * kMinAngularSize), sprite.cosine, sprite.sine, color,
                     sprite.shape);
        }
        rlEnd();
        rlSetTexture(0);
        // El polvo usa la mezcla normal y EndBlendMode no vaciaría el lote:
        // se dibujaría después, escribiendo profundidad.
        rlDrawRenderBatchActive();
        EndBlendMode();
        rlEnableDepthMask();
    }
}

void SpriteCloud::drawGlow(const Camera3D& camera, Vector3 position, float size, Color color, SpriteShape shape,
                           float rotation) const {
    Axes axes{};
    const Vector3 offset = position - camera.position;
    if (Vector3DotProduct(offset, camera.target - camera.position) <= 0.0f) return;
    // De frente al ojo, no a la pantalla: si no, el plano cortaría la esfera en los bordes.
    axes.forward = Vector3Normalize(offset);
    axes.right = Vector3Normalize(Vector3CrossProduct(axes.forward, camera.up));
    axes.up = Vector3CrossProduct(axes.right, axes.forward);
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlSetTexture(atlas_.id);
    rlBegin(RL_QUADS);
    emitQuad(position, axes, size, std::cos(rotation), std::sin(rotation), color, shape);
    rlEnd();
    rlSetTexture(0);
    EndBlendMode();
    rlEnableDepthMask();
}

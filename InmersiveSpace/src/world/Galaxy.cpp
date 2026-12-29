#include "world/Galaxy.h"

#include <algorithm>
#include <cmath>
#include <random>

#include "raymath.h"
#include "rlgl.h"
#include "world/Noise.h"

namespace {

constexpr int kTextureSize = 256;
constexpr float kFadeStart = 0.8f;
// Muy cerca se notaría que son planas: se desvanecen antes.
constexpr float kNearInvisible = 0.18f;
constexpr float kNearVisible = 0.35f;

Texture2D generateTexture(int variant, unsigned int seed) {
    const float arms = variant % 2 == 0 ? 2.0f : 3.0f;
    const float twist = 3.2f + static_cast<float>(variant) * 0.7f;

    Image image = GenImageColor(kTextureSize, kTextureSize, BLANK);
    Color* pixels = static_cast<Color*>(image.data);
    for (int y = 0; y < kTextureSize; ++y) {
        for (int x = 0; x < kTextureSize; ++x) {
            const float px = 2.0f * (static_cast<float>(x) + 0.5f) / kTextureSize - 1.0f;
            const float py = 2.0f * (static_cast<float>(y) + 0.5f) / kTextureSize - 1.0f;
            const float r = std::sqrt(px * px + py * py);
            const float edge = 1.0f - smoothRange(0.55f, 1.0f, r);
            const float angle = std::atan2(py, px);
            const float wave = 0.5f + 0.5f * std::cos(arms * (angle - twist * std::log(r + 0.08f)));
            const float dust = fractalNoise({px * 7.0f, py * 7.0f, 0.5f}, 4, seed);
            const float disc = std::exp(-r * 2.6f) * (0.18f + 1.5f * wave * wave * dust);
            const float core = std::exp(-r * r * 55.0f);

            const float alpha = std::clamp((disc + core) * edge, 0.0f, 1.0f);
            Color color = ColorLerp({255, 232, 195, 255}, {135, 165, 255, 255}, smoothRange(0.05f, 0.5f, r));
            color.a = static_cast<unsigned char>(alpha * 255.0f);
            pixels[y * kTextureSize + x] = color;
        }
    }
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&texture);
    SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
    return texture;
}

}  // namespace

GalaxyField::GalaxyField(int count, float range, unsigned int seed) : range_(range) {
    for (int i = 0; i < kTextureCount; ++i) {
        textures_[static_cast<std::size_t>(i)] = generateTexture(i, seed + static_cast<unsigned int>(i) * 100);
    }
    constexpr Color kTints[] = {{255, 255, 255, 255}, {255, 205, 190, 255}, {190, 215, 255, 255}, {235, 195, 255, 255}};
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> coordinate(-range, range);
    std::uniform_real_distribution<float> axis(-1.0f, 1.0f);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    std::uniform_int_distribution<int> index(0, 3);

    galaxies_.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        Galaxy galaxy{};
        galaxy.offset.x = coordinate(rng);
        galaxy.offset.y = coordinate(rng);
        galaxy.offset.z = coordinate(rng);
        galaxy.up.x = axis(rng);
        galaxy.up.y = axis(rng);
        galaxy.up.z = axis(rng);
        galaxy.radius = Lerp(300.0f, 1100.0f, unit(rng));
        galaxy.flatness = Lerp(0.25f, 1.0f, unit(rng));
        galaxy.tint = kTints[index(rng)];
        galaxy.texture = index(rng);
        galaxies_.push_back(galaxy);
    }
}

GalaxyField::~GalaxyField() {
    for (const Texture2D& texture : textures_) UnloadTexture(texture);
}

void GalaxyField::update(Vector3 displacement) {
    for (Galaxy& galaxy : galaxies_) {
        galaxy.offset -= displacement;
        galaxy.offset.x = std::remainder(galaxy.offset.x, 2.0f * range_);
        galaxy.offset.y = std::remainder(galaxy.offset.y, 2.0f * range_);
        galaxy.offset.z = std::remainder(galaxy.offset.z, 2.0f * range_);
    }
}

void GalaxyField::draw(const Camera3D& camera) const {
    const Vector3 forward = Vector3Normalize(camera.target - camera.position);

    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    for (const Galaxy& galaxy : galaxies_) {
        const float distance = Vector3Length(galaxy.offset);
        if (Vector3DotProduct(galaxy.offset, forward) <= -galaxy.radius) continue;
        const float closeness = distance / range_;
        const float fade = std::min((1.0f - closeness) / (1.0f - kFadeStart), 1.0f) *
                           smoothRange(kNearInvisible, kNearVisible, closeness);
        if (fade <= 0.0f) continue;

        const Vector3 facing = galaxy.offset / distance;
        const Vector3 right = Vector3Normalize(Vector3CrossProduct(facing, galaxy.up));
        const Vector3 r = right * galaxy.radius;
        const Vector3 u = Vector3CrossProduct(right, facing) * (galaxy.radius * galaxy.flatness);
        const Vector3 center = camera.position + galaxy.offset;
        const Vector3 a = center - r - u, b = center + r - u, c = center + r + u, d = center - r + u;

        rlSetTexture(textures_[static_cast<std::size_t>(galaxy.texture)].id);
        rlBegin(RL_QUADS);
        rlColor4ub(galaxy.tint.r, galaxy.tint.g, galaxy.tint.b, static_cast<unsigned char>(fade * 255.0f));
        rlTexCoord2f(0.0f, 1.0f);
        rlVertex3f(a.x, a.y, a.z);
        rlTexCoord2f(1.0f, 1.0f);
        rlVertex3f(b.x, b.y, b.z);
        rlTexCoord2f(1.0f, 0.0f);
        rlVertex3f(c.x, c.y, c.z);
        rlTexCoord2f(0.0f, 0.0f);
        rlVertex3f(d.x, d.y, d.z);
        rlEnd();
    }
    rlSetTexture(0);
    EndBlendMode();  // envía lo pendiente antes de restaurar el estado
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

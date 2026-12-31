#include "world/Beacon.h"

#include <algorithm>
#include <cmath>

#include "entities/ShipModel.h"
#include "raymath.h"
#include "rlgl.h"

namespace {

constexpr float kMinScale = 0.032f;   // por unidad de distancia: de lejos no se encoge más
constexpr float kDrawnAt = 150.0f;    // distancia máxima a la que se dibuja, con el mismo tamaño aparente
constexpr float kFlashSize = 7.0f;    // respecto a la nave, que mide unos 5
constexpr float kGain = 1.25f;        // para que se distinga bien al soltarla
constexpr int kInsetWidth = 536, kInsetHeight = 232;  // el doble de lo que ocupa
constexpr float kScreenGamma = 2.2f;

Vector3 seenAs(float shift) {
    const Color tint = Beacon::color(shift);
    return Vector3{static_cast<float>(tint.r), static_cast<float>(tint.g), static_cast<float>(tint.b)} * (kGain * Beacon::brightness(shift) / 255.0f);
}

// Nave de ese tamaño con el morro hacia heading, girada sobre sí misma.
Matrix placed(Vector3 position, Vector3 heading, float roll, float scale) {
    const Vector3 back = Vector3Negate(heading);
    const Vector3 side = Vector3Normalize(Vector3CrossProduct({0.0f, 1.0f, 0.0f}, back));
    const Vector3 top = Vector3CrossProduct(back, side);
    const Vector3 x = (side * std::cos(roll) + top * std::sin(roll)) * scale;
    const Vector3 y = (top * std::cos(roll) - side * std::sin(roll)) * scale;
    const Vector3 z = back * scale;
    return {x.x, y.x, z.x, position.x, x.y, y.y, z.y, position.y, x.z, y.z, z.z, position.z, 0.0f, 0.0f, 0.0f, 1.0f};
}

}  // namespace

Beacon::Beacon() {
    constexpr int kSide = 64;
    Image image = GenImageColor(kSide, kSide, BLACK);
    for (int y = 0; y < kSide; ++y) {
        for (int x = 0; x < kSide; ++x) {
            const float r = std::hypot(static_cast<float>(x) - 31.5f, static_cast<float>(y) - 31.5f) / 31.5f;
            const float edge = std::max(1.0f - r, 0.0f);
            const float light = std::min(edge * edge * 0.45f + std::exp(-r * r * 60.0f), 1.0f);
            ImageDrawPixel(&image, x, y, ColorBrightness(WHITE, light - 1.0f));
        }
    }
    glow_ = LoadTextureFromImage(image);
    UnloadImage(image);
    SetTextureFilter(glow_, TEXTURE_FILTER_BILINEAR);
    inset_ = LoadRenderTexture(kInsetWidth, kInsetHeight);
    SetTextureFilter(inset_.texture, TEXTURE_FILTER_BILINEAR);
}

Beacon::~Beacon() {
    UnloadTexture(glow_);
    UnloadRenderTexture(inset_);
}

Color Beacon::color(float shift) {
    // Ajuste habitual del color de un cuerpo negro.
    const float t = std::max(kKelvin * shift, 600.0f) / 100.0f;
    const auto channel = [](float v) { return static_cast<unsigned char>(Clamp(v, 0.0f, 255.0f)); };
    if (t > 66.0f) {
        return {channel(329.7f * std::pow(t - 60.0f, -0.1332f)), channel(288.1f * std::pow(t - 60.0f, -0.0755f)), 255, 255};
    }
    return {255, channel(99.47f * std::log(t) - 161.12f), t > 19.0f ? channel(138.52f * std::log(t - 10.0f) - 305.04f) : static_cast<unsigned char>(0), 255};
}

float Beacon::brightness(float shift) {
    return std::pow(shift, 4.0f / kScreenGamma);
}

void Beacon::drawFlash(const Camera3D& view, Vector3 position, float size, const Look& look) const {
    const float level = Clamp(brightness(look.shift) * look.flash, 0.0f, 1.0f);
    if (level < 0.004f) return;
    const Color tint = ColorBrightness(color(look.shift), level - 1.0f);
    rlDrawRenderBatchActive();
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    DrawBillboard(view, glow_, position, size, tint);
    DrawBillboard(view, glow_, position, size * 0.6f, tint);  // las dos pasan de 1 y dan resplandor
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    EndBlendMode();
}

void Beacon::draw(const ShipModel& ship, const Camera3D& view, Vector3 position, Vector3 heading, const Look& look) const {
    if (brightness(look.shift) < 0.004f) return;
    const Vector3 toEye = view.position - position;
    const float distance = Vector3Length(toEye);
    if (distance < 0.1f) return;
    // Agrandada tocaría el disco y el agujero: se dibuja más cerca, donde no se cruza con ellos.
    const float drawn = std::min(distance, kDrawnAt);
    const Vector3 place = view.position - toEye * (drawn / distance);
    const float scale = std::max(drawn / distance, drawn * kMinScale);
    // Iluminada desde este lado: a contraluz no se distinguiría.
    const Vector3 sun = Vector3Normalize(toEye / distance + Vector3{0.3f, 0.7f, 0.0f});
    ship.draw(placed(place, heading, look.roll, scale), sun, seenAs(look.shift));
    // Por delante de la nave, para que no lo tape.
    drawFlash(view, place + toEye * std::min(3.0f * scale / distance, 0.5f * drawn / distance), kFlashSize * scale, look);
}

void Beacon::drawInset(const ShipModel& ship, Rectangle area, const Look& look) const {
    const Camera3D view{{4.6f, 2.5f, 5.2f}, {0.0f, 0.0f, -0.2f}, {0.0f, 1.0f, 0.0f}, 40.0f, CAMERA_PERSPECTIVE};
    BeginTextureMode(inset_);
    ClearBackground({4, 6, 14, 255});
    BeginMode3D(view);
    if (brightness(look.shift) >= 0.004f) {
        ship.draw(placed({}, {0.0f, 0.0f, -1.0f}, look.roll, 1.0f), Vector3Normalize({0.7f, 0.8f, 0.6f}), seenAs(look.shift));
        drawFlash(view, Vector3Normalize(view.position) * 2.5f, kFlashSize * 0.7f, look);
    }
    EndMode3D();
    EndTextureMode();
    DrawTexturePro(inset_.texture, {0.0f, 0.0f, static_cast<float>(kInsetWidth), -static_cast<float>(kInsetHeight)}, area, {}, 0.0f, WHITE);
}

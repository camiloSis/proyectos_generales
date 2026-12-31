#include "ui/ErgosphereMap.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"
#include "ui/Fonts.h"

namespace {

constexpr Color kPanel{4, 6, 14, 215}, kMuted{160, 172, 198, 255}, kShip{120, 200, 255, 255};
constexpr Color kEdge{255, 190, 80, 255}, kHorizon{120, 255, 210, 255};
constexpr float kScale = 36.0f;  // píxeles por M

}  // namespace

void ErgosphereMap::draw(const Fonts& fonts, Vector2 corner, float spin, const kerr::Drag& ship) {
    const Vector2 middle{corner.x + kWidth / 2.0f, corner.y + 114.0f};
    const float horizon = 2.0f * kerr::horizon(spin);
    // side: 1 a la derecha del eje, -1 a la izquierda.
    const auto at = [&](float r, float cosine, float side) {
        const float flat = std::sqrt((r * r + spin * spin) * std::max(1.0f - cosine * cosine, 0.0f));
        return Vector2{middle.x + side * flat * kScale, middle.y - r * cosine * kScale};
    };
    DrawRectangleRounded({corner.x, corner.y, kWidth, kHeight}, 0.07f, 8, kPanel);
    fonts.draw("Ergosfera, corte por el eje", corner.x + 16.0f, corner.y + 10.0f, 17.0f, kMuted);

    constexpr int kParts = 48;
    for (int i = 0; i < kParts; ++i) {
        const float from = std::cos(PI * static_cast<float>(i) / kParts), to = std::cos(PI * static_cast<float>(i + 1) / kParts);
        for (const float side : {-1.0f, 1.0f}) {
            const Vector2 outA = at(kerr::ergosphere(spin, from), from, side), outB = at(kerr::ergosphere(spin, to), to, side);
            const Vector2 inA = at(horizon, from, side), inB = at(horizon, to, side);
            // Los vértices van en sentido antihorario: a la izquierda del eje se invierten.
            const auto fill = [side](Vector2 a, Vector2 b, Vector2 c, Color color) { side > 0.0f ? DrawTriangle(a, b, c, color) : DrawTriangle(a, c, b, color); };
            fill(inA, inB, outB, Fade(kEdge, 0.28f));
            fill(inA, outB, outA, Fade(kEdge, 0.28f));
            DrawLineEx(outA, outB, 1.8f, kEdge);
            DrawLineEx(inA, inB, 1.8f, kHorizon);
        }
    }
    DrawLineEx({middle.x, middle.y - 78.0f}, {middle.x, middle.y + 78.0f}, 1.0f, Fade(kMuted, 0.6f));
    // El anillo singular, cortado por el plano del dibujo.
    if (spin > 0.02f) {
        for (const float side : {-1.0f, 1.0f}) DrawCircleV(at(0.0f, 0.0f, side), 3.0f, {255, 100, 60, 255});
    }
    fonts.drawCentered("Horizonte", middle.x, middle.y - 8.0f, 14.0f, kHorizon);
    if (spin > 0.02f) fonts.draw("Ergosfera", middle.x + 66.0f, middle.y + 48.0f, 14.0f, kEdge);

    // Lejos, la nave queda en el borde del dibujo.
    Vector2 offset = at(static_cast<float>(ship.r), static_cast<float>(ship.cosine), 1.0f) - middle;
    const float fit = std::min({1.0f, 134.0f / std::max(std::fabs(offset.x), 1.0f), 72.0f / std::max(std::fabs(offset.y), 1.0f)});
    const Vector2 spot = middle + offset * fit;
    if (fit < 1.0f) {
        DrawCircleLinesV(spot, 5.0f, kShip);
    } else {
        DrawCircleV(spot, 5.0f, kShip);
        DrawCircleV(spot, 2.0f, WHITE);
    }
    const char* note = spin <= 0.02f          ? "Sin giro no hay ergosfera"
                       : ship.r < ship.horizon ? "Dentro del horizonte"
                       : ship.inside()         ? "Aquí nada puede quedarse quieto"
                                               : "Fuera: el motor aún puede frenar el giro";
    fonts.drawCentered(note, corner.x + kWidth / 2.0f, corner.y + kHeight - 24.0f, 15.0f, ship.inside() ? kEdge : kMuted);
}

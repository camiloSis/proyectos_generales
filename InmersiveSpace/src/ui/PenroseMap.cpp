#include "ui/PenroseMap.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"
#include "systems/PhysicalFall.h"
#include "ui/Fonts.h"

namespace {

using Point = PhysicalFall::Point;

constexpr double kQuarter = 1.5707963267948966;  // pi/2
constexpr Color kPanel{4, 6, 14, 215}, kText{235, 240, 250, 255}, kMuted{160, 172, 198, 255};
constexpr Color kHorizon{120, 255, 210, 255}, kSingularity{255, 90, 70, 255}, kCone{255, 205, 90, 255}, kShip{120, 200, 255, 255};
constexpr float kMargin = 16.0f;

void band(const Vector2* points, int count, Color color) {
    for (int i = 1; i + 1 < count; ++i) {
        // El orden de los vértices depende de la figura: se prueban los dos.
        DrawTriangle(points[0], points[i], points[i + 1], color);
        DrawTriangle(points[0], points[i + 1], points[i], color);
    }
}

}  // namespace

void PenroseMap::draw(const Fonts& fonts, Vector2 corner, const PhysicalFall& fall) {
    const float scale = (kWidth - 2.0f * kMargin) / static_cast<float>(3.0 * kQuarter);
    const auto at = [&](double x, double y) {
        return Vector2{corner.x + kMargin + static_cast<float>(x + kQuarter) * scale, corner.y + 53.0f + static_cast<float>(kQuarter - y) * scale};
    };
    const auto line = [&](double x0, double y0, double x1, double y1, float width, Color color) { DrawLineEx(at(x0, y0), at(x1, y1), width, color); };
    const float dim = fall.active() ? 1.0f : 0.35f;

    DrawRectangleRounded({corner.x, corner.y, kWidth, kHeight}, 0.07f, 8, kPanel);
    fonts.draw("Diagrama de Penrose", corner.x + kMargin, corner.y + 10.0f, 17.0f, kMuted);

    // Interior del agujero, y curvas a distancia constante.
    const Vector2 inside[]{at(0.0, 0.0), at(kQuarter, kQuarter), at(-kQuarter, kQuarter)};
    band(inside, 3, Fade(kSingularity, 0.10f * dim));
    for (const double r : {0.6, 0.9, 1.1, 1.5, 2.5}) {
        constexpr int kParts = 40;
        Vector2 last{};
        for (int i = 0; i <= kParts; ++i) {
            const Point p = PhysicalFall::diagram(r, 24.0 * i / kParts - 12.0 + r);
            const Vector2 now = at(p.x, p.y);
            if (i > 0) DrawLineEx(last, now, 1.0f, Fade(r < 1.0 ? kSingularity : kMuted, 0.28f * dim));
            last = now;
        }
    }

    // Cono futuro: dos rayos de luz a 45 grados hasta donde acaban.
    const double r = fall.distance();
    const Point ship = PhysicalFall::diagram(r);
    if (fall.active()) {
        const double leftEnd = kQuarter - ship.y;
        // Hacia fuera termina en el infinito; dentro, también en la singularidad.
        const bool escapes = r > 1.0;
        const double rightEnd = escapes ? 0.5 * (2.0 * kQuarter - ship.x - ship.y) : leftEnd;
        const Vector2 tip = at(ship.x, ship.y), right = at(ship.x + rightEnd, ship.y + rightEnd), left = at(ship.x - leftEnd, ship.y + leftEnd);
        if (escapes) {
            const Vector2 cone[]{tip, right, at(kQuarter, kQuarter), left};
            band(cone, 4, Fade(kCone, 0.22f));
        } else {
            const Vector2 cone[]{tip, right, left};
            band(cone, 3, Fade(kCone, 0.32f));
        }
        DrawLineEx(tip, right, 1.6f, kCone);
        DrawLineEx(tip, left, 1.6f, kCone);
    }

    // Bordes: infinito (gris), horizonte (verde) y singularidad (roja, en zigzag).
    line(kQuarter, kQuarter, 2.0 * kQuarter, 0.0, 1.5f, Fade(kMuted, 0.9f * dim));
    line(2.0 * kQuarter, 0.0, kQuarter, -kQuarter, 1.5f, Fade(kMuted, 0.9f * dim));
    line(0.0, 0.0, kQuarter, -kQuarter, 1.0f, Fade(kMuted, 0.5f * dim));
    line(0.0, 0.0, -kQuarter, kQuarter, 1.0f, Fade(kMuted, 0.5f * dim));
    line(0.0, 0.0, kQuarter, kQuarter, 2.4f, Fade(kHorizon, dim));
    constexpr int kTeeth = 36;
    for (int i = 0; i < kTeeth; ++i) {
        const Vector2 a = at(-kQuarter + 2.0 * kQuarter * i / kTeeth, kQuarter), b = at(-kQuarter + 2.0 * kQuarter * (i + 1) / kTeeth, kQuarter);
        const float up = i % 2 == 0 ? 0.0f : -4.0f, next = i % 2 == 0 ? -4.0f : 0.0f;
        DrawLineEx({a.x, a.y + up}, {b.x, b.y + next}, 1.8f, Fade(kSingularity, dim));
    }
    const Vector2 top = at(0.0, kQuarter), outer = at(1.5 * kQuarter, 0.5 * kQuarter), edge = at(0.5 * kQuarter, 0.5 * kQuarter);
    fonts.drawCentered("Singularidad", top.x, top.y - 20.0f, 14.0f, Fade(kSingularity, dim));
    fonts.draw("Infinito", outer.x + 6.0f, outer.y - 14.0f, 14.0f, Fade(kMuted, dim));
    fonts.draw("Horizonte", edge.x - 78.0f, edge.y + 10.0f, 14.0f, Fade(kHorizon, dim));

    const float note = corner.y + kHeight - 24.0f;
    if (!fall.active()) {
        fonts.drawCentered("No disponible en vuelo libre", corner.x + kWidth / 2.0f, corner.y + 116.0f, 19.0f, kText, true);
        fonts.drawCentered("Fuera del horizonte, F: caída física", corner.x + kWidth / 2.0f, note, 15.0f, kMuted);
        return;
    }

    // Camino recorrido.
    constexpr int kParts = 60;
    const double from = std::sqrt(fall.startDistance()), to = std::sqrt(r);
    Vector2 last{};
    for (int i = 0; i <= kParts; ++i) {
        const double s = from + (to - from) * i / kParts;
        const Point p = PhysicalFall::diagram(s * s);
        const Vector2 now = at(p.x, p.y);
        if (i > 0) DrawLineEx(last, now, 2.2f, kShip);
        last = now;
    }
    DrawCircleV(at(ship.x, ship.y), 4.5f, kShip);
    DrawCircleV(at(ship.x, ship.y), 2.0f, WHITE);
    fonts.drawCentered(r > 1.0 ? "Aún hay futuros que escapan" : "Todo futuro acaba en la singularidad", corner.x + kWidth / 2.0f, note, 15.0f,
                       r > 1.0 ? kMuted : kSingularity);
}

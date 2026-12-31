#include "world/RingGate.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"
#include "rlgl.h"
#include "world/BodyPainter.h"
#include "world/GravityLens.h"

namespace {

constexpr float kSmallest = 14.0f;

}  // namespace

RingGate::RingGate() : screen_(GenMeshPlane(2.0f, 2.0f, 1, 1)), material_("lens", "antiverse") {}

RingGate::~RingGate() {
    UnloadMesh(screen_);
}

void RingGate::place(Vector3 center, Vector3 axis, float radius) {
    center_ = center;
    axis_ = axis;
    radius_ = radius;
}

bool RingGate::open() const {
    return material_.ready() && radius_ > kSmallest;
}

bool RingGate::crossed(Vector3 from, Vector3 to) const {
    const float a = Vector3DotProduct(from - center_, axis_), b = Vector3DotProduct(to - center_, axis_);
    if ((a < 0.0f) == (b < 0.0f)) return false;
    return Vector3Distance(Vector3Lerp(from, to, a / (a - b)), center_) < radius_;
}

float RingGate::gap(Vector3 from, Vector3 to) const {
    // Por tramos cortos: el anillo es curvo y no hay una fórmula sencilla.
    const int parts = 1 + static_cast<int>(Vector3Distance(from, to));
    float nearest = 1.0e9f;
    for (int i = 0; i <= parts; ++i) {
        const Vector3 offset = Vector3Lerp(from, to, static_cast<float>(i) / static_cast<float>(parts)) - center_;
        const float height = Vector3DotProduct(offset, axis_);
        nearest = std::min(nearest, std::hypot(Vector3Length(offset - axis_ * height) - radius_, height));
    }
    return nearest;
}

void RingGate::drawBeyond(const Camera3D& view, Texture2D sky, bool beyond, float shown, float unit) const {
    if (shown <= 0.0f) return;
    material_.set("toCenter", (center_ - view.position) / unit);
    material_.set("axis", axis_);
    material_.set("ring", radius_ / unit);
    material_.set("beyond", beyond ? 1 : 0);
    material_.set("shown", shown);
    material_.setCubemaps(sky, sky);
    drawLensScreen(material_, screen_, view, unit);
}

void RingGate::drawRing(const BodyPainter& painter, Vector3 eye, float shown, float time) const {
    if (shown <= 0.0f) return;
    const Vector3 u = Vector3Normalize(Vector3CrossProduct(axis_, {0.0f, 0.0f, 1.0f}));
    const Vector3 v = Vector3CrossProduct(axis_, u);
    constexpr int kSides = 120;
    const float step = 2.0f * PI / static_cast<float>(kSides);
    // Sobre el fondo y detrás de la nave, que se dibuja después.
    painter.beginBeams();
    rlDisableDepthTest();
    for (int i = 0; i < kSides; ++i) {
        const float a = step * static_cast<float>(i);
        const Vector3 from = center_ + (u * std::cos(a) + v * std::sin(a)) * radius_;
        const Vector3 to = center_ + (u * std::cos(a + step) + v * std::sin(a + step)) * radius_;
        const float wave = 0.75f + 0.25f * std::sin(a * 7.0f - time * 5.0f) * std::sin(a * 3.0f + time * 3.1f);
        const float thin = 0.0016f * Vector3Distance(eye, from);  // de lejos, al menos un par de píxeles
        painter.line(from, to, std::max(3.4f, thin * 4.0f), Fade({255, 90, 40, 255}, 0.30f * wave * shown));
        painter.line(from, to, std::max(1.3f, thin * 2.0f), Fade({255, 170, 90, 255}, 0.75f * wave * shown));
        painter.line(from, to, std::max(0.45f, thin), Fade({255, 250, 235, 255}, shown));
    }
    painter.endBeams();
    rlEnableDepthTest();
}

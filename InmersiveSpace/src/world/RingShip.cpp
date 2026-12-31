#include "world/RingShip.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/MeshBuilder.h"

namespace {

// Deben coincidir con ringship.fs.
enum Material { Plating, Glass, Dark, Panel, Beacon };

constexpr float kRadius = RingShip::kRadiusMeters / config::kMetersPerUnit;
constexpr int kModules = 12;
constexpr int kArms = 4;
constexpr float kHubRadius = 2.2f, kHubHalf = 3.0f;
constexpr float kBoom = 11.0f;  // mástil trasero, a lo largo del eje
constexpr Color kWhite{205, 208, 212, 255}, kGray{142, 148, 158, 255}, kSteel{96, 102, 112, 255}, kFoil{178, 140, 78, 255};
constexpr Color kNight{44, 47, 54, 255}, kLit{255, 214, 150, 255}, kBlue{34, 48, 92, 255}, kRed{255, 60, 44, 255};

struct Place {
    Vector3 axes[3];  // a lo largo del giro, hacia fuera y a lo largo del eje
    Vector3 center;
    Vector3 at(float along, float out, float axial) const {
        return center + axes[0] * along + axes[1] * out + axes[2] * axial;
    }
};

Place placeAt(float turn) {
    const Vector3 out{std::cos(turn), std::sin(turn), 0.0f};
    return {{{-out.y, out.x, 0.0f}, out, {0.0f, 0.0f, 1.0f}}, out * kRadius};
}

void addWindows(MeshBuilder& b, const Place& p, float half, float axial, int count) {
    b.part(Glass);
    for (const float side : {-1.0f, 1.0f}) {
        for (const float deck : {-0.62f, 0.62f}) {
            for (int i = 0; i < count; ++i) {
                const float along = half * (2.0f * (static_cast<float>(i) + 0.5f) / static_cast<float>(count) - 1.0f);
                b.casing(p.at(along, deck, side * axial), p.axes, {0.24f, 0.17f, 0.05f}, 0.04f, kLit);
            }
        }
    }
}

void addHabitat(MeshBuilder& b, const Place& p) {
    b.part(Plating);
    b.casing(p.center, p.axes, {2.9f, 1.55f, 1.9f}, 0.42f, kWhite);
    b.casing(p.at(0.0f, 1.62f, 0.0f), p.axes, {2.2f, 0.16f, 1.2f}, 0.08f, kSteel);  // el suelo queda hacia fuera
    b.casing(p.at(0.0f, -1.6f, 0.0f), p.axes, {1.0f, 0.22f, 0.8f}, 0.1f, kGray);
    addWindows(b, p, 2.2f, 1.9f, 5);
}

void addTanks(MeshBuilder& b, const Place& p) {
    b.part(Plating);
    b.casing(p.center, p.axes, {1.5f, 1.0f, 1.3f}, 0.25f, kGray);
    for (const float side : {-1.0f, 1.0f}) {
        const float z = side * 1.2f;
        b.prism(p.at(-2.0f, 0.0f, z), p.at(2.0f, 0.0f, z), 1.12f, 1.12f, 16, kFoil);
        b.prism(p.at(2.0f, 0.0f, z), p.at(2.7f, 0.0f, z), 1.12f, 0.45f, 16, kWhite);
        b.prism(p.at(-2.0f, 0.0f, z), p.at(-2.7f, 0.0f, z), 1.12f, 0.45f, 16, kWhite);
        for (const float x : {-1.0f, 1.0f}) b.prism(p.at(x - 0.1f, 0.0f, z), p.at(x + 0.1f, 0.0f, z), 1.2f, 1.2f, 16, kSteel);
    }
}

void addWorkshop(MeshBuilder& b, const Place& p) {
    b.part(Plating);
    b.casing(p.center, p.axes, {2.5f, 1.3f, 1.5f}, 0.3f, kGray);
    b.casing(p.at(-0.9f, 0.0f, 0.0f), p.axes, {0.7f, 1.55f, 1.75f}, 0.25f, kWhite);
    addWindows(b, p, 1.0f, 1.5f, 2);
    // Impulsores para arrancar y frenar el giro.
    b.part(Dark);
    for (const float side : {-1.0f, 1.0f}) {
        b.prism(p.at(1.5f, 0.0f, side * 1.5f), p.at(1.5f, 0.0f, side * 2.3f), 0.35f, 0.75f, 14, kNight);
        b.prism(p.at(0.8f, 1.3f, side * 0.7f), p.at(1.3f, 1.75f, side * 0.7f), 0.18f, 0.32f, 10, kNight);
    }
}

void addHub(MeshBuilder& b) {
    const auto z = [](float at) { return Vector3{0.0f, 0.0f, at}; };
    b.part(Plating);
    b.prism(z(-kHubHalf), z(kHubHalf), kHubRadius, kHubRadius, 20, kWhite);
    b.prism(z(kHubHalf), z(kHubHalf + 0.9f), kHubRadius, 1.2f, 20, kGray);
    b.prism(z(-kHubHalf), z(-kHubHalf - 0.9f), kHubRadius, 0.8f, 20, kGray);
    for (const float at : {-1.9f, 1.9f}) b.prism(z(at - 0.18f), z(at + 0.18f), kHubRadius + 0.15f, kHubRadius + 0.15f, 20, kSteel);
    b.prism(z(-kHubHalf), z(-kBoom), 0.42f, 0.42f, 10, kSteel);
    // Radiadores a los lados del mástil y antena en la punta.
    for (const float side : {-1.0f, 1.0f}) {
        b.part(Panel);
        b.box({side * 3.2f, 0.0f, -7.6f}, {5.4f, 0.12f, 4.6f}, kBlue);
        b.part(Plating);
        b.box({side * 3.2f, 0.0f, -7.6f}, {5.6f, 0.24f, 0.16f}, kSteel);
    }
    b.prism(z(-kBoom), z(-kBoom - 1.1f), 0.25f, 1.7f, 18, kWhite);
    b.part(Dark);  // boca de atraque
    b.prism(z(kHubHalf + 0.9f), z(kHubHalf + 1.35f), 0.95f, 0.95f, 16, kNight);
    b.part(Glass);
    b.prism(z(kHubHalf + 1.33f), z(kHubHalf + 1.38f), 0.7f, 0.7f, 16, kLit);
    b.part(Beacon);
    b.prism({0.0f, 2.3f, 2.7f}, {0.0f, 2.6f, 2.7f}, 0.14f, 0.1f, 8, kRed);
}

Mesh makeHull() {
    MeshBuilder b;
    constexpr float kStep = 2.0f * PI / static_cast<float>(kModules);
    for (int i = 0; i < kModules; ++i) {
        const Place p = placeAt(kStep * static_cast<float>(i));
        if (i % 3 == 0) addHabitat(b, p);
        if (i % 3 == 1) addTanks(b, p);
        if (i % 3 == 2) addWorkshop(b, p);
        // Pasillo hasta el siguiente módulo, con sus juntas.
        const Place next = placeAt(kStep * static_cast<float>(i + 1));
        const Vector3 from = p.at(2.2f, 0.0f, 0.0f), to = next.at(-2.2f, 0.0f, 0.0f);
        b.part(Plating);
        b.prism(from, to, 0.72f, 0.72f, 12, kGray);
        for (const float t : {0.35f, 0.65f}) {
            b.prism(Vector3Lerp(from, to, t - 0.04f), Vector3Lerp(from, to, t + 0.04f), 0.86f, 0.86f, 12, kSteel);
        }
        b.part(Beacon);
        if (i % 3 == 1) b.prism(p.at(0.0f, 1.0f, 0.0f), p.at(0.0f, 1.35f, 0.0f), 0.13f, 0.1f, 8, kRed);
    }
    for (int i = 0; i < kArms; ++i) {
        const Place p = placeAt(2.0f * PI * static_cast<float>(i) / static_cast<float>(kArms));
        b.part(Plating);
        b.prism(p.axes[1] * (kHubRadius - 0.2f), p.axes[1] * (kRadius - 1.5f), 0.5f, 0.5f, 12, kWhite);
        for (const float at : {5.0f, 8.0f, 11.0f}) b.prism(p.axes[1] * (at - 0.12f), p.axes[1] * (at + 0.12f), 0.64f, 0.64f, 12, kSteel);
        for (const float side : {-1.0f, 1.0f}) {  // tirantes
            b.prism(p.axes[1] * kHubRadius + p.axes[2] * (side * 1.9f), p.at(0.0f, -1.5f, side * 1.2f), 0.1f, 0.1f, 6, kSteel);
        }
    }
    addHub(b);
    return b.upload();
}

float toSegment(Vector3 point, Vector3 a, Vector3 b) {
    const Vector3 along = b - a;
    const float t = Clamp(Vector3DotProduct(point - a, along) / Vector3DotProduct(along, along), 0.0f, 1.0f);
    return Vector3Distance(point, a + along * t);
}

}  // namespace

RingShip::RingShip() : hull_(makeHull()), paint_("ringship", "ringship") {}

RingShip::~RingShip() {
    UnloadMesh(hull_);
}

void RingShip::update(float dt) {
    angle_ = std::fmod(angle_ + 2.0f * PI / kPeriod * dt, 2.0f * PI);
}

float RingShip::gravity() const {
    const float rate = 2.0f * PI / kPeriod;
    return rate * rate * kRadiusMeters / 9.80665f;
}

float RingShip::reach() {
    return kRadius + 2.0f;
}

float RingShip::distance(Vector3 point) const {
    // El aro, que los módulos llenan casi por completo, el eje y los brazos.
    const float flat = std::hypot(point.x, point.y);
    float nearest = std::hypot(flat - kRadius, point.z) - 1.9f;
    nearest = std::min(nearest, toSegment(point, {0.0f, 0.0f, -kHubHalf}, {0.0f, 0.0f, kHubHalf}) - kHubRadius);
    nearest = std::min(nearest, toSegment(point, {0.0f, 0.0f, -kHubHalf}, {0.0f, 0.0f, -kBoom}) - 0.8f);
    for (int i = 0; i < kArms; ++i) {
        const Vector3 out = placeAt(angle_ + 2.0f * PI * static_cast<float>(i) / static_cast<float>(kArms)).axes[1];
        nearest = std::min(nearest, toSegment(point, {}, out * kRadius) - 0.55f);
    }
    // Radiadores, que giran con la nave, y antena.
    const float c = std::cos(angle_), s = std::sin(angle_);
    const Vector3 away{std::max(std::fabs(point.x * c + point.y * s) - 6.0f, 0.0f), std::max(std::fabs(point.y * c - point.x * s) - 0.12f, 0.0f),
                       std::max(std::fabs(point.z + 7.6f) - 2.3f, 0.0f)};
    nearest = std::min(nearest, Vector3Length(away));
    return std::min(nearest, Vector3Distance(point, {0.0f, 0.0f, -kBoom - 0.6f}) - 1.7f);
}

void RingShip::draw(Vector3 center, const Vector3 (&frame)[3], const Light& light, Vector3 eye, float time, float shown) const {
    if (!paint_.ready() || shown <= 0.0f) return;
    const float c = std::cos(angle_), s = std::sin(angle_);
    const Vector3 x = frame[0] * c + frame[1] * s, y = frame[1] * c - frame[0] * s, z = frame[2];
    const Matrix place{x.x, y.x, z.x, center.x, x.y, y.y, z.y, center.y, x.z, y.z, z.z, center.z, 0.0f, 0.0f, 0.0f, 1.0f};
    paint_.set("sun", light.sun);
    paint_.set("planet", light.planet);
    paint_.set("eye", eye);
    paint_.set("time", time);
    paint_.set("shown", shown);
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    paint_.draw(hull_, place);
    rlEnableBackfaceCulling();
}

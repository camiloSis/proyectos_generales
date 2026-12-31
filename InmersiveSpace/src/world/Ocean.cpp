#include "world/Ocean.h"

#include <cmath>
#include <random>

#include "raymath.h"
#include "rlgl.h"

namespace {

constexpr int kSpokes = 240;
constexpr int kRings = 270;  // en total caben en índices de 16 bits
constexpr float kNearRing = 2.5f;
constexpr float kFarRing = 15000.0f;

constexpr double kGravity = 12.75;  // 1,3 veces la de la Tierra
const Vector2 kGiantDirection = Vector2Normalize({0.22f, 0.97f});
constexpr float kFrontWidth = 620.0f;
constexpr float kBackWidth = 1400.0f;
constexpr float kLean = 0.5f;  // cuánto se adelanta la cresta respecto a su altura
constexpr double kSwayNumber = 2.0 * PI / 8000.0;

Mesh makeGrid() {
    Mesh mesh{};
    mesh.vertexCount = 1 + kSpokes * kRings;
    mesh.triangleCount = kSpokes + 2 * kSpokes * (kRings - 1);
    mesh.vertices = static_cast<float*>(MemAlloc(static_cast<unsigned int>(mesh.vertexCount) * 3 * sizeof(float)));
    mesh.indices = static_cast<unsigned short*>(MemAlloc(static_cast<unsigned int>(mesh.triangleCount) * 3 * sizeof(unsigned short)));
    float* v = mesh.vertices + 3;  // el primero es el centro
    for (int ring = 0; ring < kRings; ++ring) {
        const float r = kNearRing * std::pow(kFarRing / kNearRing, static_cast<float>(ring) / static_cast<float>(kRings - 1));
        for (int spoke = 0; spoke < kSpokes; ++spoke) {
            const float angle = 2.0f * PI * static_cast<float>(spoke) / static_cast<float>(kSpokes);
            *v++ = r * std::cos(angle);
            *v++ = 0.0f;
            *v++ = r * std::sin(angle);
        }
    }
    unsigned short* index = mesh.indices;
    const auto at = [](int ring, int spoke) { return static_cast<unsigned short>(1 + ring * kSpokes + spoke % kSpokes); };
    const auto triangle = [&](unsigned short a, unsigned short b, unsigned short c) {
        *index++ = a;
        *index++ = b;
        *index++ = c;
    };
    for (int spoke = 0; spoke < kSpokes; ++spoke) triangle(0, at(0, spoke + 1), at(0, spoke));
    for (int ring = 0; ring + 1 < kRings; ++ring) {
        for (int spoke = 0; spoke < kSpokes; ++spoke) {
            triangle(at(ring, spoke), at(ring, spoke + 1), at(ring + 1, spoke));
            triangle(at(ring + 1, spoke), at(ring, spoke + 1), at(ring + 1, spoke + 1));
        }
    }
    UploadMesh(&mesh, false);
    return mesh;
}

double wrapAngle(double angle) {
    return std::remainder(angle, 2.0 * PI);
}

}  // namespace

Ocean::Ocean(unsigned int seed) : grid_(makeGrid()), water_("ocean", "ocean") {
    // De mar de fondo a olas cortas, y cuanto más cortas, más repartidas en rumbo.
    constexpr float kLengths[] = {180.0f, 120.0f, 74.0f, 47.0f, 31.0f, 19.0f, 12.0f, 7.5f};
    constexpr float kAmplitudes[] = {3.2f, 2.2f, 1.4f, 0.8f, 0.5f, 0.28f, 0.16f, 0.09f};
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> turn(-1.0f, 1.0f);
    for (int i = 0; i < 8; ++i) {
        const float angle = 0.9f + turn(rng) * (0.45f + 0.26f * static_cast<float>(i));
        waves_.push_back({{std::cos(angle), std::sin(angle)}, kAmplitudes[i], kLengths[i], PI * static_cast<double>(turn(rng))});
    }
}

Ocean::~Ocean() {
    UnloadMesh(grid_);
}

void Ocean::advancePhases(double x, double z, double dt) {
    for (Wave& wave : waves_) {
        const double k = 2.0 * PI / static_cast<double>(wave.length);
        const double along = static_cast<double>(wave.direction.x) * x + static_cast<double>(wave.direction.y) * z;
        // En aguas profundas las olas largas corren más.
        wave.phase = wrapAngle(wave.phase + k * along - std::sqrt(kGravity * k) * dt);
    }
    const double gx = static_cast<double>(kGiantDirection.x), gz = static_cast<double>(kGiantDirection.y);
    giant_ = std::remainder(giant_ + gx * x + gz * z - static_cast<double>(kGiantSpeed) * dt, static_cast<double>(kGiantSpacing));
    sway_ = wrapAngle(sway_ + kSwayNumber * (gx * z - gz * x));
    originX_ += x;
    originZ_ += z;
}

void Ocean::update(float dt) {
    advancePhases(0.0, 0.0, static_cast<double>(dt));
}

void Ocean::shift(Vector3 offset) {
    level_ += offset.y;
    slide(offset);
}

void Ocean::slide(Vector3 offset) {
    advancePhases(-static_cast<double>(offset.x), -static_cast<double>(offset.z), 0.0);
}

Vector3 Ocean::giantDirection() const {
    return {kGiantDirection.x, 0.0f, kGiantDirection.y};
}

float Ocean::giantAhead(Vector3 position) const {
    const float along = kGiantDirection.x * position.x + kGiantDirection.y * position.z + static_cast<float>(giant_);
    return std::remainder(along, kGiantSpacing);
}

void Ocean::placeGiant(Vector3 position, float ahead) {
    giant_ += static_cast<double>(ahead - giantAhead(position));
}

float Ocean::giantHeightNear(Vector3 position) const {
    const float across = kGiantDirection.x * position.z - kGiantDirection.y * position.x;
    return kGiantHeight * (0.88f + 0.12f * std::sin(static_cast<float>(kSwayNumber) * across + static_cast<float>(sway_)));
}

// Igual que waterAt en waves.glsl.
Ocean::Point Ocean::waterAt(float x, float z) const {
    Vector3 moved{};
    for (const Wave& wave : waves_) {
        const float k = 2.0f * PI / wave.length;
        const float angle = k * (wave.direction.x * x + wave.direction.y * z) + static_cast<float>(wave.phase);
        const float c = std::cos(angle) * wave.amplitude;
        moved += Vector3{wave.direction.x * c, std::sin(angle) * wave.amplitude, wave.direction.y * c};
    }
    const float along = giantAhead({x, 0.0f, z});
    const float width = along > 0.0f ? kFrontWidth : kBackWidth;
    const float swell = std::exp(-along * along / (width * width));
    const float h = swell * giantHeightNear({x, 0.0f, z});
    moved += Vector3{kGiantDirection.x * kLean, 1.0f, kGiantDirection.y * kLean} * h;
    return {moved, swell};
}

Ocean::Point Ocean::surfaceUnder(Vector3 position) const {
    // El agua también se desplaza de lado: se busca qué punto de la rejilla acabó aquí. Se
    // acerca a medias en cada paso: en la pared de la ola, el paso completo oscilaría.
    float x = position.x, z = position.z;
    Point point = waterAt(x, z);
    for (int i = 0; i < 16; ++i) {
        const float dx = position.x - (x + point.moved.x), dz = position.z - (z + point.moved.z);
        if (dx * dx + dz * dz < 1e-4f) break;
        x += dx * 0.8f;
        z += dz * 0.8f;
        point = waterAt(x, z);
    }
    return point;
}

float Ocean::heightAt(Vector3 position) const {
    return level_ + surfaceUnder(position).moved.y;
}

float Ocean::swellAt(Vector3 position) const {
    return surfaceUnder(position).swell;
}

void Ocean::draw(const Camera3D& view, Vector3 sun, float time) const {
    if (!water_.ready()) return;
    for (std::size_t i = 0; i < waves_.size(); ++i) {
        const Wave& wave = waves_[i];
        const int index = static_cast<int>(i);
        water_.set(TextFormat("waves[%i]", index), Vector4{wave.direction.x, wave.direction.y, wave.amplitude, wave.length});
        water_.set(TextFormat("phases[%i]", index), static_cast<float>(wave.phase));
    }
    water_.set("giant", Vector4{kGiantDirection.x, kGiantDirection.y, static_cast<float>(giant_), kGiantHeight});
    water_.set("giantShape", Vector4{kFrontWidth, kBackWidth, kGiantSpacing, kLean});
    water_.set("giantSway", Vector2{static_cast<float>(kSwayNumber), static_cast<float>(sway_)});
    water_.set("eye", view.position);
    water_.set("origin", Vector2{static_cast<float>(originX_), static_cast<float>(originZ_)});
    water_.set("seaLevel", level_);
    water_.set("gridStep", 2.0f * PI / static_cast<float>(kSpokes));
    water_.set("sun", sun);
    water_.set("time", time);
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    water_.draw(grid_, MatrixIdentity());
    rlEnableBackfaceCulling();
}

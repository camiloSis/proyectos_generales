#include "world/Snowfall.h"

#include <cmath>
#include <random>

#include "raymath.h"
#include "rlgl.h"

namespace {
constexpr float kRange = 90.0f;  // lado del cubo
}

Snowfall::Snowfall(int count, unsigned int seed) : material_("snow", "snow") {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    flakes_.triangleCount = count * 2;
    flakes_.vertexCount = count * 6;
    const auto vertices = static_cast<unsigned int>(flakes_.vertexCount);
    flakes_.vertices = static_cast<float*>(MemAlloc(vertices * 3 * sizeof(float)));
    flakes_.texcoords = static_cast<float*>(MemAlloc(vertices * 2 * sizeof(float)));
    constexpr float kCorners[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
    for (int i = 0; i < count; ++i) {
        const float x = unit(rng), y = unit(rng), z = unit(rng);
        for (int k = 0; k < 6; ++k) {
            const int v = i * 6 + k;
            flakes_.vertices[v * 3] = x;
            flakes_.vertices[v * 3 + 1] = y;
            flakes_.vertices[v * 3 + 2] = z;
            flakes_.texcoords[v * 2] = kCorners[k][0];
            flakes_.texcoords[v * 2 + 1] = kCorners[k][1];
        }
    }
    UploadMesh(&flakes_, false);
}

Snowfall::~Snowfall() {
    UnloadMesh(flakes_);
}

void Snowfall::update(Vector3 wind, float dt) {
    wind_ = wind;
    shift(wind * dt);
}

void Snowfall::draw(const Camera3D& view, Vector3 velocity) const {
    if (!material_.ready()) return;
    const auto wrap = [](double value) { return static_cast<float>(value - std::floor(value / static_cast<double>(kRange)) * static_cast<double>(kRange)); };
    const Vector3 eye = view.position;
    material_.set("eye", eye);
    material_.set("start", Vector3{wrap(drift_[0] - static_cast<double>(eye.x)), wrap(drift_[1] - static_cast<double>(eye.y)),
                                   wrap(drift_[2] - static_cast<double>(eye.z))});
    material_.set("range", kRange);
    material_.set("streak", (wind_ - velocity) * 0.014f);
    rlDrawRenderBatchActive();
    BeginBlendMode(BLEND_ALPHA);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    material_.draw(flakes_, MatrixIdentity());
    rlEnableBackfaceCulling();
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    EndBlendMode();
}

#include "entities/ShipModel.h"

#include <cmath>

#include "core/AssetManager.h"
#include "entities/Ship.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/BodyPainter.h"

namespace {

void drawPlaceholder() {
    constexpr Color kHull{190, 200, 215, 255};
    constexpr Color kHullDark{120, 130, 150, 255};
    constexpr Color kWing{70, 95, 150, 255};
    constexpr Color kCockpit{60, 180, 230, 255};

    DrawCylinderEx({0.0f, 0.0f, 0.5f}, {0.0f, 0.0f, -2.6f}, 0.55f, 0.05f, 12, kHull);
    DrawCylinderEx({0.0f, 0.0f, 1.6f}, {0.0f, 0.0f, 0.5f}, 0.4f, 0.55f, 12, kHullDark);
    DrawSphere({0.0f, 0.35f, -0.3f}, 0.32f, kCockpit);

    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();  // las alas y la cola se ven por ambos lados
    DrawTriangle3D({0.3f, 0.0f, -0.8f}, {0.3f, 0.0f, 1.4f}, {2.6f, -0.2f, 1.5f}, kWing);
    DrawTriangle3D({-0.3f, 0.0f, -0.8f}, {-2.6f, -0.2f, 1.5f}, {-0.3f, 0.0f, 1.4f}, kWing);
    DrawTriangle3D({0.0f, 0.3f, 0.4f}, {0.0f, 0.3f, 1.5f}, {0.0f, 1.3f, 1.6f}, kWing);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    for (const float x : {-0.74f, 0.74f}) {
        DrawCylinderEx({x, 0.0f, 1.75f}, {x, 0.0f, 0.4f}, 0.24f, 0.2f, 10, kHullDark);
    }
}

}  // namespace

ShipModel::ShipModel() {
    const std::string file = assets::path("models/ship.obj");
    if (!FileExists(file.c_str())) {
        TraceLog(LOG_WARNING, "RECURSOS: falta '%s', se usa una figura simple", file.c_str());
        return;
    }
    model_ = LoadModel(file.c_str());
    loaded_ = IsModelValid(model_);
    if (!loaded_) return;

    // Todos los materiales comparten un shader, que se libera aparte.
    lit_ = assets::loadShader(model_.materials[0], "lit", "lit");
    if (!lit_) return;
    shader_ = model_.materials[0].shader;
    for (int i = 1; i < model_.materialCount; ++i) model_.materials[i].shader = shader_;
    sunLocation_ = GetShaderLocation(shader_, "sunDirection");
    seenLocation_ = GetShaderLocation(shader_, "seen");
}

ShipModel::~ShipModel() {
    if (lit_) UnloadShader(shader_);
    if (loaded_) UnloadModel(model_);  // no libera shaders
}

void ShipModel::draw(const Ship& ship, Vector3 sunDirection, Matrix deformation) const {
    const Vector3 position = ship.position();
    const Matrix transform = MatrixMultiply(MatrixMultiply(QuaternionToMatrix(ship.orientation()), deformation),
                                            MatrixTranslate(position.x, position.y, position.z));
    draw(transform, sunDirection, {1.0f, 1.0f, 1.0f});
}

void ShipModel::draw(Matrix transform, Vector3 sunDirection, Vector3 seen) const {
    if (lit_) {
        SetShaderValue(shader_, sunLocation_, &sunDirection, SHADER_UNIFORM_VEC3);
        SetShaderValue(shader_, seenLocation_, &seen, SHADER_UNIFORM_VEC3);
    }
    rlDrawRenderBatchActive();
    if (loaded_) {
        for (int i = 0; i < model_.meshCount; ++i) {
            DrawMesh(model_.meshes[i], model_.materials[model_.meshMaterial[i]], transform);
        }
    }

    rlPushMatrix();
    rlMultMatrixf(MatrixToFloat(transform));
    if (!loaded_) drawPlaceholder();
    const auto channel = [](float value, float share) { return static_cast<unsigned char>(value * Clamp(share, 0.0f, 1.0f)); };
    const Color nozzle{channel(255.0f, seen.x), channel(160.0f, seen.y), channel(60.0f, seen.z), 255};
    for (const float x : {-0.74f, 0.74f}) {
        DrawCylinderEx({x, 0.0f, 1.80f}, {x, 0.0f, 1.74f}, 0.17f, 0.17f, 12, nozzle);
    }
    rlPopMatrix();
}

void ShipModel::drawFlames(const Ship& ship, const BodyPainter& painter, float time) const {
    const float thrust = 0.25f + 0.75f * Clamp(ship.speed() / 60.0f, 0.0f, 1.0f);
    const float flicker = 1.0f + 0.08f * std::sin(time * 47.0f) + 0.05f * std::sin(time * 83.0f);
    const float length = (1.4f * thrust + 5.0f * ship.turbo()) * flicker;
    const Color color = ColorLerp({255, 140, 50, 255}, {110, 170, 255, 255}, ship.turbo());
    const Vector3 back = Vector3RotateByQuaternion({0.0f, 0.0f, 1.0f}, ship.orientation());
    painter.beginBeams();
    for (int i = 0; i < 2; ++i) painter.beam(ship.enginePosition(i), back, length, 0.34f, 0.12f, color, 0);
    painter.endBeams();
}

#include "world/GravityLens.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"

namespace {

Vector3 rgb(Color color) {
    return {static_cast<float>(color.r) / 255.0f, static_cast<float>(color.g) / 255.0f,
            static_cast<float>(color.b) / 255.0f};
}

struct LensGeometry {
    Vector3 axis;       // de la cámara al agujero
    float depth;        // del punto, a lo largo del eje
    float toLens;
    Vector3 offset;     // del eje a la dirección del punto, en el plano del agujero
};

LensGeometry geometryOf(Vector3 point, Vector3 eye, Vector3 center) {
    LensGeometry g{};
    g.toLens = std::max(Vector3Distance(center, eye), 0.001f);
    g.axis = (center - eye) / g.toLens;
    const Vector3 ray = point - eye;
    g.depth = Vector3DotProduct(ray, g.axis);
    if (g.depth > 0.0f) g.offset = (ray - g.axis * g.depth) * (g.toLens / g.depth);
    return g;
}

}  // namespace

void reflectFrame(Vector3 (&frame)[3], Vector3 normal) {
    // T·(I - 2nnᵀ), con T por columnas.
    const Vector3 image = (frame[0] * normal.x + frame[1] * normal.y + frame[2] * normal.z) * 2.0f;
    frame[0] -= image * normal.x;
    frame[1] -= image * normal.y;
    frame[2] -= image * normal.z;
}

Vector3 apparentPosition(Vector3 point, Vector3 eye, Vector3 center, float shadow) {
    if (shadow <= 0.0f) return point;
    const LensGeometry g = geometryOf(point, eye, center);
    if (g.depth <= g.toLens) return point;  // delante del agujero no hay desvío
    const float ring = 2.0f * shadow * (g.depth - g.toLens) * g.toLens / g.depth;  // anillo de Einstein, al cuadrado
    const float beta = std::max(Vector3Length(g.offset), 0.001f);
    const float theta = 0.5f * (beta + std::sqrt(beta * beta + 4.0f * ring));
    return eye + (g.axis + g.offset * (theta / beta / g.toLens)) * g.depth;
}

GravityLens::GravityLens()
    : screen_(GenMeshPlane(2.0f, 2.0f, 1, 1)), hole_("lens", "blackhole"), wormhole_("lens", "wormhole") {
    for (const ShaderMaterial* material : {&hole_, &wormhole_}) {
        material->set("clipPlanes", Vector2{static_cast<float>(config::kNearPlane), static_cast<float>(config::kFarPlane)});
    }
}

GravityLens::~GravityLens() {
    UnloadMesh(screen_);
}

void GravityLens::draw(const Camera3D& camera, const LensScene& scene, Texture2D here, Texture2D there,
                       float time) const {
    const ShaderMaterial& material = scene.wormhole ? wormhole_ : hole_;
    const Vector3 forward = Vector3Normalize(camera.target - camera.position);
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, camera.up));
    const float height = std::tan(camera.fovy * DEG2RAD * 0.5f);
    const Matrix projection = rlGetMatrixProjection();
    const float aspect = projection.m5 / projection.m0;
    material.set("viewRight", right * (height * aspect));
    material.set("viewUp", Vector3CrossProduct(right, forward) * height);
    material.set("viewForward", forward);
    material.set("radius", scene.radius);

    Vector3 toCenter = (scene.center - camera.position) / scene.radius;
    if (scene.wormhole) {
        bool swapped = scene.otherSide;
        Vector3 frame[3] = {scene.frame[0], scene.frame[1], scene.frame[2]};
        const float distance = Vector3Length(toCenter);
        if (distance < 1.0f && distance > 0.0f) {
            // La cámara va detrás de la nave: aún no ha pasado al otro lado.
            const Vector3 normal = toCenter / -distance;
            reflectFrame(frame, normal);
            toCenter = normal * (2.0f - distance);
            swapped = !swapped;
        }
        if (swapped) std::swap(here, there);
        material.set("frameX", frame[0]);
        material.set("frameY", frame[1]);
        material.set("frameZ", frame[2]);
    } else {
        // Quieto justo en el horizonte no se puede estar.
        const float distance = Vector3Length(toCenter);
        if (distance < 1.02f) toCenter = toCenter * (1.02f / std::max(distance, 0.001f));
        material.set("time", time);
        material.set("hasDisc", scene.disc ? 1 : 0);
        material.set("discAxis", scene.discAxis);
        material.set("discSide", scene.discSide);
        material.set("discInner", scene.discInner);
        material.set("discOuter", scene.discOuter);
        material.set("discColor", rgb(scene.color));
        material.set("halo", scene.halo);
        material.set("discRate", scene.discRate);
        material.set("hotSpot", Vector4{scene.hotSpot.x, scene.hotSpot.y, scene.hotSpot.z, scene.flare});
        material.set("starStretch", scene.starStretch);
        const Vector3 star = (scene.starPosition - scene.center) / scene.radius;
        material.set("star", Vector4{star.x, star.y, star.z, scene.starRadius / scene.radius});
        material.set("starColor", rgb(scene.starColor));
        material.set("starLook", Vector2{scene.starCells, scene.starActivity});
    }
    material.set("toCenter", toCenter);
    material.setCubemaps(here, there);

    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    material.draw(screen_, MatrixIdentity());
    rlEnableBackfaceCulling();
}

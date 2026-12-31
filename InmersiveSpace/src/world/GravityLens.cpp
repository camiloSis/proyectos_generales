#include "world/GravityLens.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/Kerr.h"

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

Vector3 wormholeEye(Vector3 ship, Vector3 camera, Vector3 center, float radius) {
    constexpr float kBlend = 30.0f;  // mayor que la distancia de la cámara a la nave
    const float gap = std::fabs(Vector3Distance(ship, center) - radius);
    const Vector3 offset = ship + (camera - ship) * (1.0f - std::exp(-gap / kBlend)) - center;
    const float distance = std::max(Vector3Length(offset), 1e-3f);
    // Se traza en l = sqrt(r^2 - 1), que junto a la garganta cambia infinitamente rápido si r
    // avanza parejo. Aquí l crece a ritmo casi constante; a más de un radio ya es el exacto.
    const float g = std::max(distance / radius - 1.0f, 0.0f);
    const float l = g * std::sqrt((g + 2.0f) / (g + 0.5f * std::exp(-2.0f * g)));
    return center + offset * (std::sqrt(1.0f + l * l) * radius / distance);
}

void drawLensScreen(const ShaderMaterial& material, const Mesh& screen, const Camera3D& camera, float radius) {
    const Vector3 forward = Vector3Normalize(camera.target - camera.position);
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, camera.up));
    const float height = std::tan(camera.fovy * DEG2RAD * 0.5f);
    const Matrix projection = rlGetMatrixProjection();
    const float aspect = projection.m5 / projection.m0;
    material.set("viewRight", right * (height * aspect));
    material.set("viewUp", Vector3CrossProduct(right, forward) * height);
    material.set("viewForward", forward);
    material.set("radius", radius);
    material.set("clipPlanes", Vector2{static_cast<float>(config::kNearPlane), static_cast<float>(config::kFarPlane)});
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    material.draw(screen, MatrixIdentity());
    rlEnableBackfaceCulling();
}

float stillnessAt(float distance) {
    const float t = std::clamp((distance - 1.0f) / 4.0f, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

GravityLens::GravityLens(bool rotating)
    : screen_(GenMeshPlane(2.0f, 2.0f, 1, 1)), hole_("lens", "blackhole"), wormhole_("lens", "wormhole") {
    if (rotating) kerr_ = std::make_unique<ShaderMaterial>("lens", "kerr");
}

GravityLens::~GravityLens() {
    UnloadMesh(screen_);
}

void GravityLens::draw(const Camera3D& camera, const LensScene& scene, Texture2D here, Texture2D there,
                       float time) const {
    if (scene.rotating && canRotate()) {
        drawRotating(camera, scene, here, time);
        return;
    }
    const ShaderMaterial& material = scene.wormhole ? wormhole_ : hole_;
    Vector3 toCenter = (scene.center - scene.eye) / scene.radius;
    if (scene.wormhole) {
        if (scene.otherSide) std::swap(here, there);
        material.set("frameX", scene.frame[0]);
        material.set("frameY", scene.frame[1]);
        material.set("frameZ", scene.frame[2]);
    } else {
        const float distance = Vector3Length(toCenter);
        // La singularidad no se puede trazar.
        constexpr float kClosest = 0.02f;
        if (distance < kClosest) toCenter = distance > 0.0f ? toCenter * (kClosest / distance) : Vector3{0.0f, 0.0f, -kClosest};
        material.set("stillness", stillnessAt(distance));
        material.set("time", time);
        material.set("hasDisc", scene.disc ? 1 : 0);
        material.set("discAxis", scene.discAxis);
        material.set("discSide", scene.discSide);
        material.set("discInner", scene.discInner);
        material.set("discOuter", scene.discOuter);
        material.set("discColor", rgb(scene.color));
        material.set("halo", scene.halo);
        material.set("discRate", scene.discRate);
        material.set("white", scene.white ? 1 : 0);
        material.set("cinematic", scene.cinematic ? 1 : 0);
        material.set("shifting", scene.doppler);
        material.set("hotSpot", Vector4{scene.hotSpot.x, scene.hotSpot.y, scene.hotSpot.z, scene.flare});
        material.set("starStretch", scene.starStretch);
        const Vector3 star = (scene.starPosition - scene.center) / scene.radius;
        material.set("star", Vector4{star.x, star.y, star.z, scene.starRadius / scene.radius});
        material.set("starColor", rgb(scene.starColor));
        material.set("starLook", Vector2{scene.starCells, scene.starActivity});
    }
    material.set("toCenter", toCenter);
    material.setCubemaps(here, there);
    drawLensScreen(material, screen_, camera, scene.radius);
}

void GravityLens::drawRotating(const Camera3D& camera, const LensScene& scene, Texture2D sky, float time) const {
    const ShaderMaterial& material = *kerr_;
    const Vector3 side = Vector3CrossProduct(scene.discAxis, scene.discSide);
    Vector3 offset = (scene.eye - scene.center) / scene.radius;
    if (Vector3Length(offset) < 1e-4f) offset = scene.discAxis * 1e-4f;
    // Más allá del horizonte interior la métrica deja de ser fiable: no se traza desde ahí, sino desde
    // su borde, con los mismos ángulos esferoidales. Al cruzar el anillo r cambia de signo y el
    // coseno (altura / r) no, así que ese punto se mueve sin saltos.
    const float height = Vector3DotProduct(offset, scene.discAxis);
    const Vector3 level = offset - scene.discAxis * height;
    const float flat = Vector3Length(level), a = 0.5f * scene.spin;
    const float r = 0.5f * static_cast<float>(kerr::dragAt(scene.spin, 2.0f * height, 2.0f * flat).r);
    const float closest = std::max(0.02f, 1.02f * kerr::innerHorizon(scene.spin));
    if (r < closest || scene.otherSide) {
        const float sine = std::min(flat / std::sqrt(r * r + a * a), 1.0f);
        const float cosine = std::sqrt(1.0f - sine * sine) * ((height < 0.0f) != scene.otherSide ? -1.0f : 1.0f);
        const Vector3 around = flat > 1e-6f ? level / flat : scene.discSide;
        offset = around * (std::sqrt(closest * closest + a * a) * sine) + scene.discAxis * (closest * cosine);
    }
    const float distance = Vector3Length(offset);
    const float up = Vector3DotProduct(offset, scene.discAxis) / distance;
    const float above = distance - kerr::horizonAlong(scene.spin, up);
    const Vector3 local{Vector3DotProduct(offset, scene.discSide), Vector3DotProduct(offset, side), Vector3DotProduct(offset, scene.discAxis)};
    const kerr::Observer observer = kerr::observerAt(scene.spin, local, stillnessAt(1.0f + above));
    material.set("lookTime", observer.time);
    material.set("lookX", observer.axis[0]);
    material.set("lookY", observer.axis[1]);
    material.set("lookZ", observer.axis[2]);
    material.set("spin", scene.spin);
    material.set("covered", scene.covered ? 1 : 0);
    material.set("cameraAt", (camera.position - scene.center) / scene.radius);
    material.set("beyond", scene.beyond ? 1 : 0);
    material.set("backdrop", scene.backdrop ? 1 : 0);
    material.set("time", time * scene.discRate);
    material.set("discAxis", scene.discAxis);
    material.set("discSide", scene.discSide);
    material.set("discInner", scene.discInner);
    material.set("discOuter", scene.discOuter);
    material.set("discColor", rgb(scene.color));
    material.set("discShown", scene.discShown);
    material.set("heat", scene.heat);
    material.set("hottest", scene.hottest);
    material.set("shifting", scene.doppler);
    material.set("toCenter", Vector3Negate(offset));
    material.setCubemaps(sky, sky);
    drawLensScreen(material, screen_, camera, scene.radius);
}

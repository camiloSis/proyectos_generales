#include "world/FrozenClouds.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/ShaderMaterial.h"
#include "raymath.h"
#include "world/Noise.h"
#include "world/Terrain.h"

namespace {

constexpr int kAround = 96;
constexpr int kTall = 64;
constexpr double kCellSize = 430.0;  // a lo sumo una nube por celda
constexpr int kReach = 4;            // celdas a cada lado

Vector3 turned(Vector3 v, float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    return {v.x * c + v.z * s, v.y, v.z * c - v.x * s};
}

}  // namespace

FrozenClouds::FrozenClouds(unsigned int seed) : seed_(seed) {
    for (int i = 0; i < kShapes; ++i) shapes_[i] = makeShape(i);
    clouds_.reserve(static_cast<std::size_t>((2 * kReach + 1) * (2 * kReach + 1)));
}

FrozenClouds::~FrozenClouds() {
    for (const Mesh& mesh : shapes_) UnloadMesh(mesh);
}

float FrozenClouds::surface(Vector3 d, int shape) const {
    const unsigned int seed = seed_ + static_cast<unsigned int>(shape) * 57u;
    // Bultos redondeados: el valor absoluto del ruido deja surcos entre ellos.
    float puffs = 0.0f, weight = 0.5f, scale = 1.5f;
    for (int i = 0; i < 4; ++i) {
        const Vector3 p{d.x * scale + 40.0f, d.y * scale + 40.0f, d.z * scale + 40.0f};
        puffs += std::sqrt(std::fabs(2.0f * valueNoise(p, seed + static_cast<unsigned int>(i)) - 1.0f)) * weight;
        weight *= 0.5f;
        scale *= 2.1f;
    }
    // Por debajo cuelgan carámbanos.
    const float down = std::max(-d.y, 0.0f);
    const float spike = valueNoise({d.x * 11.0f + 60.0f, 3.0f, d.z * 11.0f + 60.0f}, seed + 9u);
    return 0.50f + 0.62f * puffs + 0.30f * down * down * spike * spike * spike * spike;
}

Mesh FrozenClouds::makeShape(int shape) const {
    Mesh mesh{};
    mesh.vertexCount = (kAround + 1) * (kTall + 1);
    mesh.triangleCount = kAround * kTall * 2;
    const auto count = static_cast<unsigned int>(mesh.vertexCount);
    mesh.vertices = static_cast<float*>(MemAlloc(count * 3 * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(count * 3 * sizeof(float)));
    mesh.texcoords = static_cast<float*>(MemAlloc(count * 2 * sizeof(float)));
    mesh.indices = static_cast<unsigned short*>(MemAlloc(static_cast<unsigned int>(mesh.triangleCount) * 3 * sizeof(unsigned short)));
    const auto point = [&](Vector3 d) {
        d = Vector3Normalize(d);
        return d * surface(d, shape);
    };
    int v = 0;
    for (int j = 0; j <= kTall; ++j) {
        const float polar = PI * static_cast<float>(j) / static_cast<float>(kTall);
        for (int i = 0; i <= kAround; ++i, ++v) {
            const float angle = 2.0f * PI * static_cast<float>(i % kAround) / static_cast<float>(kAround);
            const Vector3 d{std::sin(polar) * std::cos(angle), std::cos(polar), std::sin(polar) * std::sin(angle)};
            const Vector3 p = point(d);
            // La normal, con dos pasos cortos sobre la superficie.
            const Vector3 a = Vector3Normalize(Vector3CrossProduct(d, std::fabs(d.y) < 0.9f ? Vector3{0.0f, 1.0f, 0.0f} : Vector3{1.0f, 0.0f, 0.0f}));
            const Vector3 b = Vector3CrossProduct(d, a);
            constexpr float kStep = 0.03f;
            Vector3 n = Vector3CrossProduct(point(d + a * kStep) - point(d - a * kStep), point(d + b * kStep) - point(d - b * kStep));
            n = Vector3Normalize(Vector3DotProduct(n, d) < 0.0f ? Vector3Negate(n) : n);
            mesh.vertices[v * 3] = p.x;
            mesh.vertices[v * 3 + 1] = p.y;
            mesh.vertices[v * 3 + 2] = p.z;
            mesh.normals[v * 3] = n.x;
            mesh.normals[v * 3 + 1] = n.y;
            mesh.normals[v * 3 + 2] = n.z;
            // En los surcos llega menos luz.
            mesh.texcoords[v * 2] = std::clamp((0.86f - Vector3Length(p)) * 3.0f, -1.0f, 1.0f);
            mesh.texcoords[v * 2 + 1] = 0.0f;
        }
    }
    unsigned short* index = mesh.indices;
    for (int j = 0; j < kTall; ++j) {
        for (int i = 0; i < kAround; ++i) {
            const auto a = static_cast<unsigned short>(j * (kAround + 1) + i);
            const auto b = static_cast<unsigned short>(a + 1);
            const auto c = static_cast<unsigned short>(a + kAround + 1);
            const auto d = static_cast<unsigned short>(c + 1);
            for (const unsigned short corner : {a, b, c, b, d, c}) *index++ = corner;
        }
    }
    UploadMesh(&mesh, false);
    return mesh;
}

void FrozenClouds::update(const Terrain& terrain, Vector3 center) {
    clouds_.clear();
    const int cx = static_cast<int>(std::floor(terrain.worldX(center.x) / kCellSize));
    const int cz = static_cast<int>(std::floor(terrain.worldZ(center.z) / kCellSize));
    for (int z = cz - kReach; z <= cz + kReach; ++z) {
        for (int x = cx - kReach; x <= cx + kReach; ++x) {
            const auto random = [&](int which) {
                const std::uint32_t mixed = seed_ + static_cast<std::uint32_t>(which) * 7919u;
                std::uint32_t h = mixed ^ static_cast<std::uint32_t>(x) * 0x8da6b343u ^ static_cast<std::uint32_t>(z) * 0xcb1ab31fu;
                h = (h ^ (h >> 15)) * 0x2c1b3c6du;
                h = (h ^ (h >> 12)) * 0x297a2d39u;
                return static_cast<float>((h ^ (h >> 15)) >> 8) / 16777215.0f;
            };
            if (random(0) > 0.62f) continue;
            const float wide = 65.0f + 95.0f * random(1) * random(1);
            Cloud cloud{};
            cloud.size = {wide * (0.8f + 0.5f * random(2)), wide * (0.36f + 0.16f * random(3)), wide * (0.8f + 0.5f * random(4))};
            cloud.turn = 2.0f * PI * random(5);
            cloud.shape = std::min(static_cast<int>(random(6) * static_cast<float>(kShapes)), kShapes - 1);
            cloud.center.x = terrain.localX((static_cast<double>(x) + 0.25 + 0.5 * static_cast<double>(random(7))) * kCellSize);
            cloud.center.z = terrain.localZ((static_cast<double>(z) + 0.25 + 0.5 * static_cast<double>(random(8))) * kCellSize);
            cloud.center.y = terrain.heightAt(cloud.center) + 130.0f + 210.0f * random(9);
            clouds_.push_back(cloud);
        }
    }
}

bool FrozenClouds::touches(Vector3 position, float radius, Vector3& normal, Vector3& push) const {
    for (const Cloud& cloud : clouds_) {
        const Vector3 offset = position - cloud.center;
        const float reach = std::max(cloud.size.x, cloud.size.z) * 1.6f + radius;
        if (Vector3Length(offset) > reach) continue;
        const Vector3 local = turned(offset, -cloud.turn) / cloud.size;
        const float distance = std::max(Vector3Length(local), 1e-4f);
        const Vector3 direction = local / distance;
        const float edge = surface(direction, cloud.shape);
        // La normal de un elipsoide; los bultos apenas la cambian.
        const Vector3 gradient = direction / cloud.size;
        const float inside = (edge - distance) / Vector3Length(gradient) + radius;
        if (inside <= 0.0f) continue;
        normal = turned(Vector3Normalize(gradient), cloud.turn);
        // Dentro, hasta la superficie en esa misma dirección: así sale siempre.
        push = distance < edge ? turned(direction * (edge - distance) * cloud.size, cloud.turn) + normal * radius : normal * inside;
        return true;
    }
    return false;
}

void FrozenClouds::draw(const ShaderMaterial& material) const {
    for (const Cloud& cloud : clouds_) {
        material.set("cloudCenter", cloud.center);
        material.set("cloudSize", cloud.size);
        material.set("cloudTurn", Vector2{std::cos(cloud.turn), std::sin(cloud.turn)});
        material.draw(shapes_[cloud.shape], MatrixIdentity());
    }
}

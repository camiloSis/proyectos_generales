#include "world/MeshBuilder.h"

#include <algorithm>
#include <cmath>

void MeshBuilder::vertex(Vector3 position, Vector3 normal, Color color) {
    points_.push_back({position, normal, {pivot_.x, pivot_.y, pivot_.z, part_}, color});
}

void MeshBuilder::quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color color) {
    const Vector3 n = Vector3Normalize(Vector3CrossProduct(b - a, c - a));
    for (const Vector3 p : {a, b, c, a, c, d}) vertex(p, n, color);
}

void MeshBuilder::box(Vector3 center, Vector3 size, Color color, Matrix turn) {
    const Vector3 h = size * 0.5f;
    const auto at = [&](float x, float y, float z) { return center + Vector3Transform({x * h.x, y * h.y, z * h.z}, turn); };
    quad(at(-1, -1, 1), at(1, -1, 1), at(1, 1, 1), at(-1, 1, 1), color);
    quad(at(1, -1, -1), at(-1, -1, -1), at(-1, 1, -1), at(1, 1, -1), color);
    quad(at(1, -1, 1), at(1, -1, -1), at(1, 1, -1), at(1, 1, 1), color);
    quad(at(-1, -1, -1), at(-1, -1, 1), at(-1, 1, 1), at(-1, 1, -1), color);
    quad(at(-1, 1, 1), at(1, 1, 1), at(1, 1, -1), at(-1, 1, -1), color);
    quad(at(-1, -1, -1), at(1, -1, -1), at(1, -1, 1), at(-1, -1, 1), color);
}

void MeshBuilder::prism(Vector3 from, Vector3 to, float r0, float r1, int sides, Color color) {
    const Vector3 axis = Vector3Normalize(to - from);
    const Vector3 u = Vector3Normalize(Vector3CrossProduct(axis, std::fabs(axis.y) < 0.9f ? Vector3{0, 1, 0} : Vector3{1, 0, 0}));
    const Vector3 v = Vector3CrossProduct(axis, u);
    const auto rim = [&](int i) {
        const float a = 2.0f * PI * static_cast<float>(i) / static_cast<float>(sides);
        return u * std::cos(a) + v * std::sin(a);
    };
    for (int i = 0; i < sides; ++i) {
        const Vector3 a = rim(i), b = rim(i + 1);
        quad(from + a * r0, from + b * r0, to + b * r1, to + a * r1, color);
        for (const Vector3 p : {to, to + a * r1, to + b * r1}) vertex(p, axis, color);
        for (const Vector3 p : {from, from + b * r0, from + a * r0}) vertex(p, Vector3Negate(axis), color);
    }
}

void MeshBuilder::casing(Vector3 center, const Vector3 (&axes)[3], Vector3 half, float bevel, Color color) {
    // Sección octogonal repetida a lo largo del primer eje, más pequeña en los extremos.
    const auto at = [&](int station, int corner) {
        const bool end = station == 0 || station == 3;
        const float x = (station < 2 ? -1.0f : 1.0f) * (half.x - (end ? 0.0f : bevel));
        const float y = half.y - (end ? bevel : 0.0f), z = half.z - (end ? bevel : 0.0f);
        const Vector2 rim[]{{y, z - bevel},  {y - bevel, z},  {bevel - y, z},  {-y, z - bevel},
                            {-y, bevel - z}, {bevel - y, -z}, {y - bevel, -z}, {y, bevel - z}};
        const Vector2 p = rim[corner % 8];
        return center + axes[0] * x + axes[1] * p.x + axes[2] * p.y;
    };
    for (int i = 0; i < 8; ++i) {
        for (int station = 0; station < 3; ++station) {
            quad(at(station, i), at(station, i + 1), at(station + 1, i + 1), at(station + 1, i), color);
        }
    }
    for (const int station : {0, 3}) {
        for (int i = 1; i < 7; i += 2) quad(at(station, 0), at(station, i), at(station, i + 1), at(station, (i + 2) % 8), color);
    }
}

void MeshBuilder::ball(Vector3 center, float radius, Color color, Color stripe) {
    constexpr int kAround = 14, kTall = 9;
    const auto at = [](int i, int j) {
        const float polar = PI * static_cast<float>(j) / static_cast<float>(kTall);
        const float angle = 2.0f * PI * static_cast<float>(i) / static_cast<float>(kAround);
        return Vector3{std::sin(polar) * std::cos(angle), std::cos(polar), std::sin(polar) * std::sin(angle)};
    };
    for (int j = 0; j < kTall; ++j) {
        const Color shade = j == 3 || j == 5 ? stripe : color;
        for (int i = 0; i < kAround; ++i) {
            const Vector3 a = at(i, j), b = at(i + 1, j), c = at(i + 1, j + 1), d = at(i, j + 1);
            for (const Vector3 p : {a, b, c, a, c, d}) vertex(center + p * radius, p, shade);
        }
    }
}

Mesh MeshBuilder::upload() const {
    Mesh mesh{};
    mesh.vertexCount = static_cast<int>(points_.size());
    mesh.triangleCount = mesh.vertexCount / 3;
    const auto count = static_cast<unsigned int>(points_.size());
    mesh.vertices = static_cast<float*>(MemAlloc(count * 3 * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(count * 3 * sizeof(float)));
    mesh.tangents = static_cast<float*>(MemAlloc(count * 4 * sizeof(float)));
    mesh.colors = static_cast<unsigned char*>(MemAlloc(count * 4));
    for (std::size_t i = 0; i < points_.size(); ++i) {
        const Point& p = points_[i];
        const float position[]{p.position.x, p.position.y, p.position.z}, normal[]{p.normal.x, p.normal.y, p.normal.z};
        const float motion[]{p.motion.x, p.motion.y, p.motion.z, p.motion.w};
        const unsigned char color[]{p.color.r, p.color.g, p.color.b, p.color.a};
        std::copy_n(position, 3, mesh.vertices + i * 3);
        std::copy_n(normal, 3, mesh.normals + i * 3);
        std::copy_n(motion, 4, mesh.tangents + i * 4);
        std::copy_n(color, 4, mesh.colors + i * 4);
    }
    UploadMesh(&mesh, false);
    return mesh;
}

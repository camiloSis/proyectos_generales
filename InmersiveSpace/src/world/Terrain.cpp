#include "world/Terrain.h"

#include <algorithm>
#include <cmath>

#include "core/ShaderMaterial.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/Frustum.h"
#include "world/Noise.h"

namespace {

constexpr int kSide = Terrain::kCells + 1;  // vértices por lado
constexpr int kMargin = 4;                  // nodos de más, para normales y sombras del relieve
constexpr int kPadded = kSide + 2 * kMargin;

// Ruido de gradiente en 2D, entre -1 y 1. Con celdas enteras no pierde precisión lejos del origen.
double gradientNoise(double x, double z, unsigned int seed) {
    const double fx = std::floor(x), fz = std::floor(z);
    const auto ix = static_cast<std::int64_t>(fx), iz = static_cast<std::int64_t>(fz);
    const double u = x - fx, v = z - fz;
    const auto corner = [&](std::int64_t cx, std::int64_t cz, double dx, double dz) {
        std::uint32_t h = seed ^ static_cast<std::uint32_t>(cx) * 0x8da6b343u ^ static_cast<std::uint32_t>(cz) * 0xd8163841u;
        h = (h ^ (h >> 15)) * 0x2c1b3c6du;
        h = (h ^ (h >> 12)) * 0x297a2d39u;
        h ^= h >> 15;
        constexpr double kDiagonal = 0.70710678;
        switch (h & 7u) {
            case 0: return dx;
            case 1: return -dx;
            case 2: return dz;
            case 3: return -dz;
            case 4: return (dx + dz) * kDiagonal;
            case 5: return (dx - dz) * kDiagonal;
            case 6: return (dz - dx) * kDiagonal;
            default: return -(dx + dz) * kDiagonal;
        }
    };
    const auto fade = [](double t) { return t * t * t * (t * (t * 6.0 - 15.0) + 10.0); };
    const double a = corner(ix, iz, u, v), b = corner(ix + 1, iz, u - 1.0, v);
    const double c = corner(ix, iz + 1, u, v - 1.0), d = corner(ix + 1, iz + 1, u - 1.0, v - 1.0);
    const double s = fade(u), t = fade(v);
    return (a + (b - a) * s + (c + (d - c) * s - a - (b - a) * s) * t) * 1.5;
}

double fractal(double x, double z, int octaves, unsigned int seed) {
    double sum = 0.0, weight = 0.5;
    for (int i = 0; i < octaves; ++i) {
        sum += gradientNoise(x, z, seed + static_cast<unsigned int>(i) * 131u) * weight;
        const double turned = x * 1.62 + z * 1.18;  // gira cada octava para no alinear el relieve
        z = z * 1.62 - x * 1.18;
        x = turned;
        weight *= 0.5;
    }
    return sum;
}

// Crestas afiladas: el ruido se dobla en cero, y cada octava pesa más donde ya hay cresta.
double ridges(double x, double z, int octaves, unsigned int seed) {
    double sum = 0.0, weight = 0.55, previous = 1.0;
    for (int i = 0; i < octaves; ++i) {
        double n = 1.0 - std::min(std::fabs(gradientNoise(x, z, seed + static_cast<unsigned int>(i) * 197u)) * 1.4, 1.0);
        n *= n;
        sum += n * weight * previous;
        previous = std::min(n * 1.4, 1.0);
        const double turned = x * 1.66 + z * 1.24;
        z = z * 1.66 - x * 1.24;
        x = turned;
        weight *= 0.5;
    }
    return sum;
}

}  // namespace

Terrain::Terrain(unsigned int seed, Vector3 center) : seed_(seed) {
    const int reach = static_cast<int>(std::ceil(kViewRadius / kChunkSize)) + 1;
    for (int z = -reach; z <= reach; ++z) {
        for (int x = -reach; x <= reach; ++x) {
            // Distancia, en bloques, desde cualquier punto del central.
            const float dx = std::max(std::fabs(static_cast<float>(x)) - 1.0f, 0.0f);
            const float dz = std::max(std::fabs(static_cast<float>(z)) - 1.0f, 0.0f);
            if (std::sqrt(dx * dx + dz * dz) * kChunkSize < kViewRadius) wanted_.push_back({x, z, x * x + z * z});
        }
    }
    std::stable_sort(wanted_.begin(), wanted_.end(), [](const Cell& a, const Cell& b) { return a.distance < b.distance; });

    for (int z = 0; z < kCells; ++z) {
        for (int x = 0; x < kCells; ++x) {
            const auto a = static_cast<unsigned short>(z * kSide + x);
            const auto b = static_cast<unsigned short>(a + 1), c = static_cast<unsigned short>(a + kSide);
            const auto d = static_cast<unsigned short>(c + 1);
            indices_.insert(indices_.end(), {a, c, b, b, c, d});
        }
    }
    heights_.resize(static_cast<std::size_t>(kPadded * kPadded));
    positions_.resize(static_cast<std::size_t>(kSide * kSide * 3));
    normals_.resize(positions_.size());
    shade_.resize(static_cast<std::size_t>(kSide * kSide * 2));

    chunks_.resize(wanted_.size());
    loaded_.reserve(chunks_.size() * 2);
    for (Chunk& chunk : chunks_) {
        chunk.mesh.vertexCount = kSide * kSide;
        chunk.mesh.triangleCount = kCells * kCells * 2;
        // UploadMesh los copia a la GPU; no son de la malla.
        chunk.mesh.vertices = positions_.data();
        chunk.mesh.normals = normals_.data();
        chunk.mesh.texcoords = shade_.data();
        chunk.mesh.indices = indices_.data();
        UploadMesh(&chunk.mesh, true);
    }
    update(center, static_cast<int>(chunks_.size()));
}

Terrain::~Terrain() {
    for (Chunk& chunk : chunks_) {
        chunk.mesh.vertices = chunk.mesh.normals = chunk.mesh.texcoords = nullptr;
        chunk.mesh.indices = nullptr;
        UnloadMesh(chunk.mesh);
    }
}

float Terrain::nodeHeight(std::int64_t nodeX, std::int64_t nodeZ) const {
    const double x = static_cast<double>(nodeX) * static_cast<double>(kCellSize);
    const double z = static_cast<double>(nodeZ) * static_cast<double>(kCellSize);
    // Deformar las coordenadas da valles y crestas sinuosos.
    const double wx = x + 130.0 * gradientNoise(x / 610.0, z / 610.0, seed_ + 1u);
    const double wz = z + 130.0 * gradientNoise(x / 610.0, z / 610.0, seed_ + 2u);
    const double plains = 95.0 * fractal(wx / 1050.0, wz / 1050.0, 4, seed_ + 10u);
    const double region = fractal(x / 2700.0 + 0.31, z / 2700.0 + 0.17, 2, seed_ + 20u);
    const double mountains = static_cast<double>(smoothRange(-0.22f, 0.30f, static_cast<float>(region)));
    const double peaks = 430.0 * ridges(wx / 820.0, wz / 820.0, 6, seed_ + 30u);
    // Bordes de hielo quebrado, en terrazas suaves.
    const double shelf = 11.0 * ridges(wx / 95.0, wz / 95.0, 2, seed_ + 40u);
    return static_cast<float>(plains + mountains * peaks + shelf * (1.0 - 0.6 * mountains));
}

void Terrain::build(Chunk& chunk, int x, int z) {
    const std::int64_t firstX = static_cast<std::int64_t>(x) * kCells - kMargin;
    const std::int64_t firstZ = static_cast<std::int64_t>(z) * kCells - kMargin;
    for (int j = 0; j < kPadded; ++j) {
        for (int i = 0; i < kPadded; ++i) {
            heights_[static_cast<std::size_t>(j * kPadded + i)] = nodeHeight(firstX + i, firstZ + j);
        }
    }
    const auto height = [&](int i, int j) {
        return heights_[static_cast<std::size_t>((j + kMargin) * kPadded + i + kMargin)];
    };
    chunk.low = 1.0e9f;
    chunk.high = -1.0e9f;
    std::size_t v = 0, s = 0;
    for (int j = 0; j < kSide; ++j) {
        for (int i = 0; i < kSide; ++i) {
            const float h = height(i, j);
            const Vector3 n = Vector3Normalize({height(i - 1, j) - height(i + 1, j), 2.0f * kCellSize,
                                                height(i, j - 1) - height(i, j + 1)});
            positions_[v] = static_cast<float>(i) * kCellSize;
            positions_[v + 1] = h;
            positions_[v + 2] = static_cast<float>(j) * kCellSize;
            normals_[v] = n.x;
            normals_[v + 1] = n.y;
            normals_[v + 2] = n.z;
            v += 3;
            // Cuánto sobresale el entorno: en las hondonadas llega menos cielo.
            const auto around = [&](int d) { return (height(i - d, j) + height(i + d, j) + height(i, j - d) + height(i, j + d)) * 0.25f - h; };
            shade_[s++] = std::clamp(around(4) / 16.0f, -1.0f, 1.0f);
            shade_[s++] = std::clamp(around(1) / 2.5f, -1.0f, 1.0f);
            chunk.low = std::min(chunk.low, h);
            chunk.high = std::max(chunk.high, h);
        }
    }
    const auto bytes = [](const std::vector<float>& data) { return static_cast<int>(data.size() * sizeof(float)); };
    UpdateMeshBuffer(chunk.mesh, RL_DEFAULT_SHADER_ATTRIB_LOCATION_POSITION, positions_.data(), bytes(positions_), 0);
    UpdateMeshBuffer(chunk.mesh, RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD, shade_.data(), bytes(shade_), 0);
    UpdateMeshBuffer(chunk.mesh, RL_DEFAULT_SHADER_ATTRIB_LOCATION_NORMAL, normals_.data(), bytes(normals_), 0);
    chunk.x = x;
    chunk.z = z;
    chunk.used = true;
}

void Terrain::update(Vector3 center, int budget) {
    const int cx = static_cast<int>(std::floor(worldX(center.x) / static_cast<double>(kChunkSize)));
    const int cz = static_cast<int>(std::floor(worldZ(center.z) / static_cast<double>(kChunkSize)));
    const int reach = wanted_.back().distance;
    std::size_t spare = 0;
    for (const Cell& cell : wanted_) {
        if (budget <= 0) return;
        const std::int64_t place = key(cx + cell.x, cz + cell.z);
        if (loaded_.count(place) != 0) continue;
        // Hay tantos bloques como celdas a la vista: si falta una, sobra alguno.
        const auto needed = [&](const Chunk& chunk) {
            const int dx = chunk.x - cx, dz = chunk.z - cz;
            if (dx * dx + dz * dz > reach) return false;
            const float ax = std::max(std::fabs(static_cast<float>(dx)) - 1.0f, 0.0f);
            const float az = std::max(std::fabs(static_cast<float>(dz)) - 1.0f, 0.0f);
            return std::sqrt(ax * ax + az * az) * kChunkSize < kViewRadius;
        };
        while (spare < chunks_.size() && chunks_[spare].used && needed(chunks_[spare])) ++spare;
        if (spare == chunks_.size()) return;
        Chunk& chunk = chunks_[spare];
        if (chunk.used) loaded_.erase(key(chunk.x, chunk.z));
        build(chunk, cx + cell.x, cz + cell.z);
        loaded_.emplace(place, spare);
        --budget;
    }
}

void Terrain::shift(Vector3 offset) {
    originX_ -= static_cast<double>(offset.x);
    originY_ -= static_cast<double>(offset.y);
    originZ_ -= static_cast<double>(offset.z);
}

float Terrain::heightAt(Vector3 position) const {
    // Sobre los mismos triángulos que se dibujan.
    const double gx = worldX(position.x) / static_cast<double>(kCellSize), gz = worldZ(position.z) / static_cast<double>(kCellSize);
    const auto x = static_cast<std::int64_t>(std::floor(gx)), z = static_cast<std::int64_t>(std::floor(gz));
    const auto u = static_cast<float>(gx - std::floor(gx)), v = static_cast<float>(gz - std::floor(gz));
    const float b = nodeHeight(x + 1, z), c = nodeHeight(x, z + 1);
    if (u + v <= 1.0f) {
        const float a = nodeHeight(x, z);
        return level() + a + (b - a) * u + (c - a) * v;
    }
    const float d = nodeHeight(x + 1, z + 1);
    return level() + d + (c - d) * (1.0f - u) + (b - d) * (1.0f - v);
}

Vector3 Terrain::normalAt(Vector3 position) const {
    constexpr float kStep = 3.0f;
    const auto h = [&](float dx, float dz) { return heightAt(position + Vector3{dx, 0.0f, dz}); };
    return Vector3Normalize({h(-kStep, 0.0f) - h(kStep, 0.0f), 2.0f * kStep, h(0.0f, -kStep) - h(0.0f, kStep)});
}

void Terrain::draw(const Camera3D& view, const ShaderMaterial& material) const {
    // Todos comparten la matriz y se separan por múltiplos exactos: los bordes coinciden bit a bit.
    const double size = static_cast<double>(kChunkSize);
    const int ax = static_cast<int>(std::floor(worldX(view.position.x) / size));
    const int az = static_cast<int>(std::floor(worldZ(view.position.z) / size));
    const Vector3 anchor{localX(ax * size), level(), localZ(az * size)};
    const float aspect = currentAspect();
    material.set("anchor", anchor);
    // El ruido del shader usa coordenadas fijas; se repiten muy lejos, donde ya no se nota.
    constexpr int kWrap = 128;
    material.set("groundOrigin", Vector2{static_cast<float>(((ax % kWrap) + kWrap) % kWrap) * kChunkSize,
                                         static_cast<float>(((az % kWrap) + kWrap) % kWrap) * kChunkSize});
    for (const Chunk& chunk : chunks_) {
        if (!chunk.used) continue;
        const Vector3 offset{static_cast<float>(chunk.x - ax) * kChunkSize, 0.0f, static_cast<float>(chunk.z - az) * kChunkSize};
        const float half = kChunkSize * 0.5f, tall = (chunk.high - chunk.low) * 0.5f;
        const Vector3 middle = anchor + offset + Vector3{half, (chunk.high + chunk.low) * 0.5f, half};
        if (!sphereInView(view, aspect, middle, std::sqrt(2.0f * half * half + tall * tall))) continue;
        material.set("chunkOffset", offset);
        material.draw(chunk.mesh, MatrixTranslate(anchor.x, anchor.y, anchor.z));
    }
}

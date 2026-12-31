#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "raylib.h"

class ShaderMaterial;

// Terreno helado sin fin, por bloques. La altura depende solo de la posición y de la semilla:
// se cargan los bloques cercanos y se reutiliza la memoria de los que quedan lejos. Los bloques
// vecinos comparten exactamente los vértices del borde, así que no hay grietas entre ellos.
class Terrain {
public:
    Terrain(unsigned int seed, Vector3 center);
    ~Terrain();
    Terrain(const Terrain&) = delete;
    Terrain& operator=(const Terrain&) = delete;

    static constexpr int kCells = 40;          // por lado de cada bloque
    static constexpr float kCellSize = 5.0f;
    static constexpr float kChunkSize = kCells * kCellSize;
    static constexpr float kViewRadius = 1700.0f;

    // Genera hasta budget bloques de los que falten, primero los cercanos.
    void update(Vector3 center, int budget);
    void shift(Vector3 offset);

    float level() const { return static_cast<float>(-originY_); }
    // Altura y normal del suelo que se ve, en la vertical de ese punto.
    float heightAt(Vector3 position) const;
    Vector3 normalAt(Vector3 position) const;

    // Coordenadas fijas del mundo, que no cambian al recentrar el origen.
    double worldX(float x) const { return static_cast<double>(x) + originX_; }
    double worldZ(float z) const { return static_cast<double>(z) + originZ_; }
    float localX(double x) const { return static_cast<float>(x - originX_); }
    float localZ(double z) const { return static_cast<float>(z - originZ_); }

    void draw(const Camera3D& view, const ShaderMaterial& material) const;

private:
    struct Chunk {
        int x = 0;
        int z = 0;
        bool used = false;
        float low = 0.0f;
        float high = 0.0f;
        Mesh mesh{};
    };
    struct Cell {
        int x, z;
        int distance;
    };
    // Altura en un nodo de la rejilla global.
    float nodeHeight(std::int64_t x, std::int64_t z) const;
    void build(Chunk& chunk, int x, int z);
    static std::int64_t key(int x, int z) { return (static_cast<std::int64_t>(x) << 32) ^ static_cast<std::uint32_t>(z); }

    unsigned int seed_;
    std::vector<Chunk> chunks_;
    std::vector<Cell> wanted_;  // celdas a la vista desde la central, de cerca a lejos
    std::unordered_map<std::int64_t, std::size_t> loaded_;
    std::vector<unsigned short> indices_;  // iguales para todos los bloques
    std::vector<float> heights_, positions_, normals_, shade_;  // de trabajo
    double originX_ = 0.0, originY_ = 0.0, originZ_ = 0.0;
};

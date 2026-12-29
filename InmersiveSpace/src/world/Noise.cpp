#include "world/Noise.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {

float hashCell(int x, int y, int z, unsigned int seed) {
    std::uint32_t h = seed;
    h ^= static_cast<std::uint32_t>(x) * 0x8da6b343u;
    h ^= static_cast<std::uint32_t>(y) * 0xd8163841u;
    h ^= static_cast<std::uint32_t>(z) * 0xcb1ab31fu;
    h = (h ^ (h >> 15)) * 0x2c1b3c6du;
    h = (h ^ (h >> 12)) * 0x297a2d39u;
    h ^= h >> 15;
    return static_cast<float>(h >> 8) / 16777215.0f;
}

float mix(float a, float b, float t) {
    return a + (b - a) * t;
}

}  // namespace

float valueNoise(Vector3 p, unsigned int seed) {
    const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
    const int x = static_cast<int>(fx), y = static_cast<int>(fy), z = static_cast<int>(fz);
    const auto fade = [](float t) { return t * t * (3.0f - 2.0f * t); };
    const float u = fade(p.x - fx), v = fade(p.y - fy), w = fade(p.z - fz);

    const auto plane = [&](int zi) {
        return mix(mix(hashCell(x, y, zi, seed), hashCell(x + 1, y, zi, seed), u),
                   mix(hashCell(x, y + 1, zi, seed), hashCell(x + 1, y + 1, zi, seed), u), v);
    };
    return mix(plane(z), plane(z + 1), w);
}

float fractalNoise(Vector3 p, int octaves, unsigned int seed) {
    float sum = 0.0f, weight = 1.0f, total = 0.0f;
    for (int i = 0; i < octaves; ++i) {
        sum += valueNoise(p, seed + static_cast<unsigned int>(i)) * weight;
        total += weight;
        weight *= 0.5f;
        p = {p.x * 2.03f, p.y * 2.03f, p.z * 2.03f};
    }
    return sum / total;
}

float smoothRange(float low, float high, float value) {
    const float t = std::clamp((value - low) / (high - low), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

#include "entities/Asteroid.h"

#include <algorithm>
#include <cmath>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"
#include "systems/Tide.h"
#include "world/Noise.h"
#include "world/Planet.h"

namespace {

constexpr float kFadeStart = 0.8f;    // desde aquí crecen poco a poco al acercarse
constexpr float kSafeStart = 90.0f;   // espacio libre alrededor del punto de partida
constexpr int kPlacementTries = 20;
constexpr float kGrowTime = 1.5f;     // segundos, los que reaparecen en órbita
constexpr std::size_t kMaxOrbiters = 200;

void subdivide(std::vector<Vector3>& out, Vector3 a, Vector3 b, Vector3 c, int depth) {
    if (depth == 0) {
        out.insert(out.end(), {a, b, c});
        return;
    }
    const Vector3 ab = Vector3Normalize(a + b), bc = Vector3Normalize(b + c), ca = Vector3Normalize(c + a);
    subdivide(out, a, ab, ca, depth - 1);
    subdivide(out, ab, b, bc, depth - 1);
    subdivide(out, ca, bc, c, depth - 1);
    subdivide(out, ab, bc, ca, depth - 1);
}

// Octaedro subdividido y deformado con ruido, con caras planas.
Mesh generateRock(unsigned int seed) {
    const Vector3 x{1.0f, 0.0f, 0.0f}, y{0.0f, 1.0f, 0.0f}, z{0.0f, 0.0f, 1.0f};
    std::vector<Vector3> points;
    for (const float sx : {-1.0f, 1.0f}) {
        for (const float sy : {-1.0f, 1.0f}) {
            for (const float sz : {-1.0f, 1.0f}) {
                // El orden depende del octante para que todas miren hacia afuera.
                if (sx * sy * sz > 0.0f) {
                    subdivide(points, x * sx, y * sy, z * sz, 3);
                } else {
                    subdivide(points, x * sx, z * sz, y * sy, 3);
                }
            }
        }
    }
    const Vector3 stretch{1.0f, 0.75f + 0.2f * valueNoise({0.5f, 0.5f, 0.5f}, seed), 0.85f};
    for (Vector3& p : points) {
        const float bumps = fractalNoise(p * 1.6f, 4, seed);
        const float craters = smoothRange(0.6f, 0.8f, valueNoise(p * 2.7f, seed + 50));
        p = p * stretch * (0.72f + 0.6f * bumps - 0.16f * craters);
    }

    Mesh mesh{};
    mesh.vertexCount = static_cast<int>(points.size());
    mesh.triangleCount = mesh.vertexCount / 3;
    const auto count = static_cast<unsigned int>(points.size());
    mesh.vertices = static_cast<float*>(MemAlloc(count * 3 * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(count * 3 * sizeof(float)));
    mesh.texcoords = static_cast<float*>(MemAlloc(count * 2 * sizeof(float)));  // en cero
    for (std::size_t i = 0; i < points.size(); ++i) {
        const std::size_t first = i - i % 3;
        const Vector3 normal = Vector3Normalize(
            Vector3CrossProduct(points[first + 1] - points[first], points[first + 2] - points[first]));
        const float p[] = {points[i].x, points[i].y, points[i].z};
        const float n[] = {normal.x, normal.y, normal.z};
        std::copy_n(p, 3, mesh.vertices + i * 3);
        std::copy_n(n, 3, mesh.normals + i * 3);
    }
    UploadMesh(&mesh, false);
    return mesh;
}

bool insidePlanet(Vector3 position, float radius, const std::vector<Planet>& planets) {
    return std::any_of(planets.begin(), planets.end(), [&](const Planet& planet) {
        return Vector3Distance(planet.position, position) < planet.radius + radius * 2.0f;
    });
}

}  // namespace

AsteroidField::AsteroidField(int count, float range, unsigned int seed, Vector3 sunDirection,
                             const std::vector<Planet>& planets)
    : sunDirection_(Vector3Normalize(sunDirection)), rng_(seed), range_(range) {
    for (int i = 0; i < kShapes; ++i) {
        const auto index = static_cast<std::size_t>(i);
        meshes_[index] = generateRock(seed + static_cast<unsigned int>(i) * 100);
        transforms_[index].reserve(static_cast<std::size_t>(count));
    }
    material_ = LoadMaterialDefault();
    material_.maps[MATERIAL_MAP_DIFFUSE].color = {150, 135, 122, 255};
    instanced_ = assets::loadShader(material_, "asteroid", "lit");
    if (instanced_) {
        lightLocation_ = GetShaderLocation(material_.shader, "light");
        lensLocation_ = GetShaderLocation(material_.shader, "lens");
        viewLocation_ = GetShaderLocation(material_.shader, "viewPosition");
    }

    std::uniform_real_distribution<float> coordinate(-range, range);
    orbiters_.reserve(kMaxOrbiters);
    asteroids_.resize(static_cast<std::size_t>(count));
    for (Asteroid& asteroid : asteroids_) {
        randomize(asteroid);
        for (int attempt = 0; attempt < kPlacementTries; ++attempt) {
            asteroid.position.x = coordinate(rng_);
            asteroid.position.y = coordinate(rng_);
            asteroid.position.z = coordinate(rng_);
            if (Vector3Length(asteroid.position) > kSafeStart + asteroid.radius &&
                !insidePlanet(asteroid.position, asteroid.radius, planets)) {
                break;
            }
        }
    }
}

AsteroidField::~AsteroidField() {
    UnloadMaterial(material_);
    for (const Mesh& mesh : meshes_) UnloadMesh(mesh);
}

void AsteroidField::randomize(Asteroid& asteroid) {
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    std::uniform_real_distribution<float> axis(-1.0f, 1.0f);
    const float size = unit(rng_);
    asteroid.radius = Lerp(config::kAsteroidMinRadius, config::kAsteroidMaxRadius, size * size);
    asteroid.health = 1 + static_cast<int>(asteroid.radius / config::kAsteroidRadiusPerHit);
    asteroid.velocity.x = axis(rng_) * config::kAsteroidDrift;
    asteroid.velocity.y = axis(rng_) * config::kAsteroidDrift;
    asteroid.velocity.z = axis(rng_) * config::kAsteroidDrift;
    asteroid.axis.x = axis(rng_);
    asteroid.axis.y = axis(rng_);
    asteroid.axis.z = axis(rng_);
    asteroid.axis = Vector3Normalize(asteroid.axis);
    asteroid.angle = unit(rng_) * 2.0f * PI;
    asteroid.spin = axis(rng_) * 0.8f;
    asteroid.shape = std::uniform_int_distribution<int>(0, kShapes - 1)(rng_);
}

void AsteroidField::respawn(Asteroid& asteroid, Vector3 center, const std::vector<Planet>& planets) {
    std::uniform_real_distribution<float> axis(-1.0f, 1.0f);
    randomize(asteroid);
    asteroid.fallen = false;
    if (orbiting_) {
        placeInOrbit(asteroid);
        return;
    }
    for (int attempt = 0; attempt < kPlacementTries; ++attempt) {
        Vector3 direction{};
        direction.x = axis(rng_);
        direction.y = axis(rng_);
        direction.z = axis(rng_);
        asteroid.position = center + Vector3Normalize(direction) * range_;
        if (!insidePlanet(asteroid.position, asteroid.radius, planets)) break;
    }
}

void AsteroidField::enterOrbits(const OrbitZone& zone) {
    orbiting_ = true;
    zone_ = zone;
    orbiters_.resize(static_cast<std::size_t>(zone.count));
    for (Asteroid& asteroid : orbiters_) {
        randomize(asteroid);
        placeInOrbit(asteroid);
        asteroid.age = 10.0f;  // los primeros ya estaban ahí
    }
}

void AsteroidField::leaveOrbits() {
    orbiting_ = false;
}

void AsteroidField::placeInOrbit(Asteroid& asteroid) {
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const bool plunges = zone_.plunging && unit(rng_) < config::kPlungingShare;
    const float distance = Lerp(zone_.inner, zone_.outer, std::sqrt(unit(rng_)));
    const float angle = unit(rng_) * 2.0f * PI;
    const float slope = (unit(rng_) - 0.5f) * 0.16f;
    const Vector3 outward = Vector3Normalize({std::cos(angle), slope, std::sin(angle)});
    const Vector3 along{std::sin(angle), 0.0f, -std::cos(angle)};
    // Menos que la velocidad circular los acerca; más, los aleja: salen elipses.
    const float speed = circularSpeed(zone_.center, distance) * (plunges ? Lerp(0.5f, 0.75f, unit(rng_)) : Lerp(0.92f, 1.08f, unit(rng_)));
    asteroid.position = zone_.center.position + Vector3RotateByQuaternion(outward, zone_.tilt) * distance;
    asteroid.velocity = Vector3RotateByQuaternion(along, zone_.tilt) * speed;
    asteroid.radius *= 0.5f;
    asteroid.age = 0.0f;
}

void AsteroidField::update(Vector3 center, float dt, const std::vector<Planet>& planets, const GravityField& gravity) {
    for (Asteroid& asteroid : all()) {
        asteroid.age += dt;
        asteroid.angle = std::remainder(asteroid.angle + asteroid.spin * dt, 2.0f * PI);
        asteroid.fallen = gravity.advance(asteroid.position, asteroid.velocity, dt);
        if (asteroid.fallen) continue;  // la partida decide cómo se destruye
        if (orbiting_) {
            if (Vector3Distance(asteroid.position, zone_.center.position) > zone_.outer * 2.5f) {
                respawn(asteroid, center, planets);
            }
            continue;
        }

        const Vector3 offset = asteroid.position - center;
        const Vector3 wrapped{std::remainder(offset.x, 2.0f * range_), std::remainder(offset.y, 2.0f * range_),
                              std::remainder(offset.z, 2.0f * range_)};
        if (Vector3Equals(wrapped, offset)) continue;
        // Entra uno nuevo por el otro lado, sin la velocidad que ganó al caer.
        const Vector3 entry = center + wrapped;
        randomize(asteroid);
        asteroid.position = entry;
        if (insidePlanet(asteroid.position, asteroid.radius, planets)) respawn(asteroid, center, planets);
    }
}

void AsteroidField::shift(Vector3 offset) {
    for (Asteroid& asteroid : all()) asteroid.position += offset;
    zone_.center.position += offset;
    zone_.light += offset;
}

void AsteroidField::draw(const Camera3D& camera, Vector4 lens, float size) {
    const Vector3 forward = Vector3Normalize(camera.target - camera.position);
    for (std::vector<Matrix>& list : transforms_) list.clear();

    if (instanced_) {
        // w = 1: la luz sale de un punto; w = 0: llega de una dirección.
        const Vector3 from = orbiting_ ? zone_.light : sunDirection_;
        const Vector4 light{from.x, from.y, from.z, orbiting_ ? 1.0f : 0.0f};
        SetShaderValue(material_.shader, lightLocation_, &light, SHADER_UNIFORM_VEC4);
        SetShaderValue(material_.shader, lensLocation_, &lens, SHADER_UNIFORM_VEC4);
        SetShaderValue(material_.shader, viewLocation_, &camera.position, SHADER_UNIFORM_VEC3);
    }
    for (const Asteroid& asteroid : all()) {
        const Vector3 offset = asteroid.position - camera.position;
        if (Vector3DotProduct(offset, forward) < -asteroid.radius * 1.5f) continue;
        const float grow = orbiting_ ? std::min(asteroid.age / kGrowTime, 1.0f)
                                     : std::min((1.0f - Vector3Length(offset) / range_) / (1.0f - kFadeStart), 1.0f);
        if (grow <= 0.0f) continue;
        const float scale = asteroid.radius * grow * size;
        Matrix shape = MatrixMultiply(MatrixScale(scale, scale, scale),
                                      QuaternionToMatrix(QuaternionFromAxisAngle(asteroid.axis, asteroid.angle)));
        if (orbiting_ && zone_.tideRadius > 0.0f) {
            const Vector3 inward = zone_.center.position - asteroid.position;
            const float distance = Vector3Length(inward);
            const float longer = tide::stretch(zone_.tideRadius / distance, config::kRockSoftness, config::kMaxStretch);
            shape = MatrixMultiply(shape, tide::deformation(inward / distance, longer));
        }
        transforms_[static_cast<std::size_t>(asteroid.shape)].push_back(MatrixMultiply(
            shape, MatrixTranslate(asteroid.position.x, asteroid.position.y, asteroid.position.z)));
    }

    rlDrawRenderBatchActive();
    for (std::size_t i = 0; i < meshes_.size(); ++i) {
        const std::vector<Matrix>& list = transforms_[i];
        if (list.empty()) continue;
        if (instanced_) {
            DrawMeshInstanced(meshes_[i], material_, list.data(), static_cast<int>(list.size()));
        } else {
            for (const Matrix& transform : list) DrawMesh(meshes_[i], material_, transform);
        }
    }
}

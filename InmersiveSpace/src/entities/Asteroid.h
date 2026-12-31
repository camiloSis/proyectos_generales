#pragma once

#include <array>
#include <random>
#include <vector>

#include "raylib.h"
#include "systems/Gravity.h"

struct Planet;

struct Asteroid {
    Vector3 position{};
    Vector3 velocity{};
    Vector3 axis{0.0f, 1.0f, 0.0f};
    float angle = 0.0f;
    float spin = 0.0f;
    float radius = 1.0f;
    int health = 1;
    int shape = 0;
    float age = 0.0f;     // al aparecer crece poco a poco
    bool fallen = false;  // cayó en un cuerpo; hay que reponerlo
};

// Zona donde giran los asteroides de un destino.
struct OrbitZone {
    int count = 0;
    float inner = 0.0f;
    float outer = 0.0f;
    Quaternion tilt{0.0f, 0.0f, 0.0f, 1.0f};
    Attractor center;
    float tideRadius = 0.0f;  // donde se rompen; 0 si nunca
    bool plunging = false;    // algunos caen hacia el centro
    Vector3 light{};  // de dónde les llega la luz
};

// Campo de asteroides alrededor de la nave, dibujado con instancing.
// La cantidad es constante: al salir del alcance o ser destruidos, reaparecen lejos.
class AsteroidField {
public:
    AsteroidField(int count, float range, unsigned int seed, Vector3 sunDirection, const std::vector<Planet>& planets);
    ~AsteroidField();
    AsteroidField(const AsteroidField&) = delete;
    AsteroidField& operator=(const AsteroidField&) = delete;

    // En un destino giran alrededor de su cuerpo central. El campo del espacio
    // profundo queda guardado hasta llamar a leaveOrbits.
    void enterOrbits(const OrbitZone& zone);
    void leaveOrbits();

    void update(Vector3 center, float dt, const std::vector<Planet>& planets, const GravityField& gravity);
    // Lo reemplaza por otro en el borde del alcance, donde no se ve aparecer.
    void respawn(Asteroid& asteroid, Vector3 center, const std::vector<Planet>& planets);
    void shift(Vector3 offset);
    // lens: centro y radio de un agujero negro que desvía su luz; w = 0 si no hay.
    // size: 0 a 1, para hacerlos desaparecer poco a poco.
    void draw(const Camera3D& camera, Vector4 lens, float size = 1.0f);

    std::vector<Asteroid>& all() { return orbiting_ ? orbiters_ : asteroids_; }
    const std::vector<Asteroid>& all() const { return orbiting_ ? orbiters_ : asteroids_; }

private:
    static constexpr int kShapes = 4;

    void randomize(Asteroid& asteroid);

    void placeInOrbit(Asteroid& asteroid);

    std::vector<Asteroid> asteroids_;
    std::vector<Asteroid> orbiters_;
    OrbitZone zone_;
    bool orbiting_ = false;
    Vector3 sunDirection_;
    int lightLocation_ = -1;
    int lensLocation_ = -1;
    int viewLocation_ = -1;
    std::array<Mesh, kShapes> meshes_{};
    std::array<std::vector<Matrix>, kShapes> transforms_;  // se reutilizan en cada cuadro
    Material material_{};
    bool instanced_ = false;
    std::mt19937 rng_;
    float range_;
};

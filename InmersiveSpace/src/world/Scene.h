#pragma once

#include <random>
#include <string>
#include <vector>

#include "raylib.h"
#include "entities/Asteroid.h"
#include "raymath.h"
#include "systems/Debris.h"
#include "systems/Gravity.h"
#include "world/BodyPainter.h"
#include "world/Destination.h"
#include "world/GravityLens.h"
#include "world/SpriteCloud.h"

enum class Look { Planet, Star, BlackHole, NeutronStar, Wormhole };

// Cuerpo esférico de una escena. La posición es relativa al centro.
struct Body {
    std::string name;
    Look look = Look::Star;
    Vector3 position{};
    float radius = 1.0f;
    float orbit = 0.0f;       // 0: quieto
    float orbitPeriod = 1.0f;  // segundos
    float phase = 0.0f;
    float spin = 0.0f;
    float spinPeriod = 60.0f;
    Color color = WHITE;
    Surface surface = Surface::Moon;
    float cells = 9.0f;
    float activity = 0.3f;
    float field = 0.0f;
    bool wind = false;
    bool rings = false;
    bool disc = false;
    bool jets = false;
    bool beams = false;
    float stretch = 1.0f;     // compañera alargada por la marea
    bool losesGas = false;
    float mu = 0.0f;  // G·M; 0 no atrae
};

// Representación de un destino. Se reconstruye en cada viaje.
class Scene {
public:
    void build(const Destination& destination, unsigned int seed);
    void update(float dt);
    void shift(Vector3 offset) { center_ += offset; }

    // lensed: el fondo ya incluye el agujero, su disco y su compañera.
    void drawSolid(const BodyPainter& painter, bool lensed) const;
    // beams: opacidad de haces y chorros.
    void drawLights(const Camera3D& camera, const BodyPainter& painter, float beams = 1.0f) const;

    LensScene lens() const;
    // Donde se ve un cuerpo si un agujero negro desvía su luz.
    Vector3 seenPosition(const Body& body, Vector3 eye) const;
    // Pasa al otro lado; normal apunta de la garganta a la nave.
    void crossWormhole(Vector3 normal);
    // Distancias al centro donde la marea rompe una roca o la nave; 0 si no pasa.
    float rockTideRadius() const { return rockTide_; }
    float shipTideRadius() const { return shipTide_; }
    DiscZone discZone() const;
    // Cayó materia: el disco brilla más por un momento.
    void feed(float amount);
    // Gas que la compañera pierde en este cuadro.
    void shedGas(Debris& debris, float dt);
    void addGravity(GravityField& field) const;
    OrbitZone asteroidZone() const;

    // El espacio profundo no tiene objeto central: usa el universo generado.
    bool isFree() const { return type_ == SceneType::Free; }
    // El destino es un agujero negro; si no, no hay horizonte que cruzar.
    bool hasHorizon() const { return !bodies_.empty() && bodies_.front().look == Look::BlackHole; }
    float arrivalDistance() const { return arrival_; }
    Vector3 center() const { return center_; }
    const std::vector<Body>& bodies() const { return bodies_; }
    SceneType type() const { return type_; }
    Vector3 worldPosition(const Body& body) const { return center_ + body.position; }

private:
    void addCentral(const Destination& destination, Look look);
    void addPlanets(const SceneSpec& spec);
    void buildNebula(const SceneSpec& spec);
    void buildGalaxy(const SceneSpec& spec);
    void addSpiral(const SceneSpec& spec, Vector3 center, float radius, Quaternion tilt, int count);
    void addLobes(float radius);
    void addWisp(Vector3 position, float size, Color color, SpriteCloud::Layer layer = SpriteCloud::Layer::Back);
    void drawOrbitsAndDust() const;
    void drawBeams(const BodyPainter& painter, float opacity) const;
    float innerRate() const;  // giro del borde interior del disco
    Vector3 randomInSphere();
    float random(float low, float high);

    float rockTide_ = 0.0f;
    float shipTide_ = 0.0f;
    float discOuter_ = 8.0f;  // en radios
    float flare_ = 0.0f;
    float spotAngle_ = 0.0f;
    float gas_ = 0.0f;  // fracción de grano pendiente
    bool otherSide_ = false;
    Vector3 frame_[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    SceneType type_ = SceneType::Free;
    float arrival_ = 800.0f;
    float dustRing_ = 0.0f;  // radio del anillo oscuro de la galaxia Sombrero
    float age_ = 0.0f;  // segundos desde la llegada
    Vector3 center_{};
    std::vector<Body> bodies_;
    OrbitZone zone_;
    SpriteCloud cloud_;
    std::mt19937 rng_;
};

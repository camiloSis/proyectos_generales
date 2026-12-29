#pragma once

#include <string>

#include "core/ChaseCamera.h"
#include "core/Input.h"
#include "entities/Asteroid.h"
#include "entities/Projectile.h"
#include "entities/Ship.h"
#include "entities/ShipModel.h"
#include "systems/Debris.h"
#include "systems/Gravity.h"
#include "systems/Particles.h"
#include "systems/SoundCue.h"
#include "world/BodyPainter.h"
#include "world/Destination.h"
#include "world/Scene.h"
#include "world/Universe.h"

struct RadarContact {
    Vector3 position;
    float size;  // píxeles
    Color color;
};

// Estado y reglas de la partida. No sabe de ventanas, teclas ni pausas.
class Simulation {
public:
    explicit Simulation(unsigned int seed);

    // Cambia de escena y deja la nave en el punto de llegada.
    void arrive(const Destination& destination);
    // Un cuadro del salto: warp va de 0 (normal) a 1 (máxima velocidad).
    void updateTravel(float warp, float dt);

    void update(const InputState& input, float dt);
    void draw();

    const Ship& ship() const { return ship_; }
    const Camera3D& camera() const { return camera_.view(); }
    Vector3 aimPoint() const;
    double distance() const { return distance_; }
    int destroyed() const { return destroyed_; }
    int crashes() const { return crashes_; }
    // Atracción sobre la nave y camino que seguiría sin motor.
    const Pull& pull() const { return pull_; }
    // Cuántas veces más larga está la nave por la marea; 1 si nada.
    float shipStretch() const { return stretch_; }
    float hull() const { return hull_; }
    const std::vector<RadarContact>& contacts() const { return contacts_; }
    float radarRange() const;
    // Sonidos pedidos desde la última llamada a clearSounds.
    const std::vector<SoundEvent>& sounds() const { return sounds_; }
    void clearSounds() { sounds_.clear(); }
    const Scene& scene() const { return scene_; }
    // Aviso temporal para el jugador; vacío si no hay ninguno.
    const std::string& message() const { return message_; }
    // 1 justo tras un choque y baja hasta 0.
    float crashFlash() const { return crashFlash_; }

private:
    void fireWeapons(const InputState& input, float dt);
    void collideShip(Vector3 before);
    void collideProjectiles();
    void destroyAsteroid(Asteroid& asteroid);
    void crash(Vector3 normal, float push);
    void hitSolid(Vector3 center, float radius, bool landable);
    void updateGravity();
    void updateAsteroids(float dt);
    void predictPath();
    void drawPath() const;
    void collideScene(Vector3 before);
    void placeAtArrival();
    void damage(float amount, const char* lossMessage);
    void feelTide(float dt);
    void tearAsteroid(Asteroid& asteroid);
    void emitExhaust(float dt);
    void updateRadar();
    void sound(SoundCue cue, Vector3 position, float volume);
    Vector3 lightDirection() const;
    void say(const char* text);
    void recenterOrigin();

    BodyPainter painter_;
    Universe universe_;
    Scene scene_;
    GravityField gravity_;
    Pull pull_;
    std::vector<Vector3> path_;
    float landedTime_ = 0.0f;  // segundos desde el último contacto suave
    AsteroidField asteroids_;
    Debris debris_;
    float stretch_ = 1.0f;
    ProjectilePool projectiles_;
    Particles particles_;
    Ship ship_;
    ShipModel shipModel_;
    ChaseCamera camera_;
    unsigned int seed_;
    // Dónde quedó la nave en el espacio profundo, para volver al mismo sitio.
    Ship deepSpaceShip_;
    std::string message_;
    float messageTime_ = 0.0f;
    std::vector<RadarContact> contacts_;
    std::vector<SoundEvent> sounds_;
    float hull_;
    float repairDelay_ = 0.0f;
    float exhaust_ = 0.0f;  // fracción de partícula pendiente
    float time_ = 0.0f;
    float warp_ = 0.0f;
    double distance_ = 0.0;  // recorrido total; no depende del origen
    float fireCooldown_ = 0.0f;
    bool leftGun_ = false;
    float crashFlash_ = 0.0f;
    int destroyed_ = 0;
    int crashes_ = 0;
};

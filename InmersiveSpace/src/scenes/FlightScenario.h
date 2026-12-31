#pragma once

#include "core/ChaseCamera.h"
#include "scenes/Scenario.h"
#include "systems/Gravity.h"
#include "systems/Particles.h"

// Base de los escenarios que se recorren en la nave: vuelo, cámara y propulsores.
class FlightScenario : public Scenario {
public:
    explicit FlightScenario(const ScenarioResources& resources);

    void update(const InputState& input, float dt) override;
    void travel(float warp, float dt) override;
    void draw() final;

    const Ship& ship() const override { return ship_; }
    const Camera3D& camera() const override { return camera_.view(); }

protected:
    virtual void steer(const InputState& input, float dt) { ship_.update(input, calm_, dt, enginePace()); }
    // Después de mover la nave y antes que la cámara.
    virtual void updatePlace(const InputState& input, float dt) = 0;
    // Mueve lo propio del lugar al recentrar el origen en la nave.
    virtual void shiftPlace(Vector3 offset) = 0;
    virtual void drawPlace(const Camera3D& view) = 0;
    virtual void drawOver(const Camera3D&) {}  // transparencias, tras la nave
    virtual Vector3 lightDirection() const = 0;
    // Velocidad que da el motor, respecto a la normal.
    virtual float enginePace() const { return 1.0f; }
    // Grados que se abre el campo de visión.
    virtual float widening(float dt);
    virtual Matrix shipShape() const;
    virtual bool shipShown() const { return true; }
    // Altura del suelo o del agua: la cámara no baja de ahí.
    virtual float floorHeight(Vector3) const { return -1.0e9f; }

    // Gira la nave, la cámara y el humo a la vez, como si el espacio los llevara.
    void carryShip(Vector3 center, Vector3 axis, float angle);
    void placeShip(Vector3 position, float yaw, float pitch);
    const ScenarioResources& resources() const { return resources_; }
    const GravityField& calm() const { return calm_; }
    Particles& particles() { return particles_; }
    void shake(float amount) { camera_.shake(amount); }
    float time() const { return time_; }
    float warp() const { return warp_; }

    Ship ship_;

private:
    void emitExhaust(float dt);
    void recenterOrigin();
    void keepCameraAbove();

    ScenarioResources resources_;
    ChaseCamera camera_;
    Particles particles_;
    GravityField calm_{1};  // vacío: cada lugar añade sus propias fuerzas
    float exhaust_ = 0.0f;     // fracción de partícula pendiente
    float time_ = 0.0f;
    float warp_ = 0.0f;
};

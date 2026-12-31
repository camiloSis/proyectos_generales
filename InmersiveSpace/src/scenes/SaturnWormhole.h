#pragma once

#include "core/ShaderMaterial.h"
#include "scenes/FlightScenario.h"
#include "world/RingShip.h"
#include "world/StarField.h"
#include "world/SkyPair.h"

// Agujero de gusano junto a Saturno. Se cruza en los dos sentidos; del otro lado
// está el otro universo. Una nave en anillo acompaña al gusano. Las flechas cambian el radio
// de la garganta y el largo del túnel.
class SaturnWormhole : public FlightScenario {
public:
    SaturnWormhole(const ScenarioResources& resources, const SceneSpec& spec);
    ~SaturnWormhole() override;

    void travel(float warp, float dt) override;
    std::string status() const override;
    std::string message() const override { return message_; }
    std::vector<ScenarioLabel> labels() const override;
    std::vector<ScenarioReadout> readouts() const override;
    const char* help() const override {
        return "Flechas izq./der.: largo del túnel    arriba/abajo: radio    Shift: turbo    M: destinos    N: sonido    Esc: pausa";
    }

protected:
    void updatePlace(const InputState& input, float dt) override;
    void shiftPlace(Vector3 offset) override;
    void drawPlace(const Camera3D& view) override;
    Vector3 lightDirection() const override { return light_; }
    float enginePace() const override;

private:
    Vector3 sunHere() const;
    void reshape(const InputState& input, float dt);
    // l, en radios, de un punto a esa distancia del centro (también en radios).
    float depthAt(float distance) const;
    void crossThroat();
    void touchSaturn();
    void say(const char* text);
    // De los ejes del universo de Saturno a los de este lado.
    Vector3 toHere(Vector3 v) const;
    Vector3 saturnCenter() const;
    Vector3 ringCenter() const;
    // La nave en los ejes del anillo.
    Vector3 fromRing() const;
    void touchRing();

    Mesh screen_{};
    ShaderMaterial lens_;
    SkyPair skies_;
    StarField stars_;
    RingShip ring_;
    float orbit_ = 0.0f;  // ángulo del vaivén del anillo
    float radius_;        // de la garganta (rho)
    float halfLength_ = 0.0f;  // del túnel (a), en unidades; con 0 es un gusano de Ellis
    Vector3 center_{};
    Vector3 saturn_{};    // respecto a la garganta, en su universo
    Vector3 light_{};     // hacia el sol, sobre la nave
    bool otherSide_ = false;
    Vector3 frame_[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    std::string message_;
    float messageTime_ = 0.0f;
};

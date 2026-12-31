#pragma once

#include <array>

#include "scenes/FlightScenario.h"
#include "systems/HoleFlight.h"
#include "world/GravityLens.h"
#include "world/Outflow.h"
#include "world/Skybox.h"

// Agujero blanco: un agujero negro sin rotación con el tiempo al revés. Por fuera es igual, también
// atrae y curva la luz, pero de su horizonte solo se sale. No hay una pared: ahí ni la luz
// avanza hacia dentro más rápido que (1 - beta) c, que se anula en el horizonte. Con G se
// lanzan rocas para comprobarlo.
class WhiteHole : public FlightScenario {
public:
    WhiteHole(const ScenarioResources& resources, const SceneSpec& spec);

    void travel(float warp, float dt) override;
    std::string status() const override;
    std::string message() const override { return message_; }
    std::vector<ScenarioLabel> labels() const override;
    std::vector<ScenarioReadout> readouts() const override;
    const char* help() const override;

protected:
    void steer(const InputState& input, float dt) override;
    void updatePlace(const InputState& input, float dt) override;
    void shiftPlace(Vector3 offset) override;
    void drawPlace(const Camera3D& view) override;
    void drawOver(const Camera3D& view) override;
    Vector3 lightDirection() const override;

private:
    struct Rock {
        bool active = false;
        bool swept = false;  // se la lleva la materia que sale
        Vector3 position{};
        Vector3 velocity{};
        float held = 0.0f;   // segundos junto al horizonte
        float age = 0.0f;
    };
    static constexpr int kRocks = 12;

    void say(const char* text);
    float distance() const;  // de la nave, en radios
    // Velocidad máxima hacia dentro a r radios, en unidades por segundo.
    static float inwardLimit(float r);
    // Adónde llega de verdad lo que intenta ir de from a to en un cuadro.
    Vector3 heldBack(Vector3 from, Vector3 to, float dt) const;
    void throwRock();
    void updateRocks(float dt);

    std::unique_ptr<Skybox> sky_;
    GravityLens lens_;
    LensScene view_;
    GravityField gravity_{1};
    HoleFlight flight_;  // nunca cruza: solo da el ritmo de vuelo
    Outflow outflow_;
    std::array<Rock, kRocks> rocks_{};
    int thrown_ = 0;
    int returned_ = 0;
    bool warned_ = false;
    std::string message_;
    float messageTime_ = 0.0f;
};

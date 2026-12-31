#pragma once

#include "scenes/FlightScenario.h"
#include "world/SkyPair.h"
#include "world/StarField.h"

// Vacío con el cielo a la vista en todas direcciones. La tecla E pasa de un
// universo al otro.
class Lookout : public FlightScenario {
public:
    Lookout(const ScenarioResources& resources, const SceneSpec& spec);

    void travel(float warp, float dt) override;
    std::string status() const override;
    const char* help() const override { return "E: cambiar de universo    M: destinos    N: sonido    Esc: pausa"; }

protected:
    void updatePlace(const InputState& input, float dt) override;
    void shiftPlace(Vector3 offset) override { stars_.shift(offset); }
    void drawPlace(const Camera3D& view) override;
    Vector3 lightDirection() const override;

private:
    SkyPair skies_;
    StarField stars_;     // cercanas: dan sensación de movimiento
    bool wanted_ = false;  // universo pedido; false es el nuestro
    bool other_ = false;   // el que se ve
    float light_ = 1.0f;   // se apaga y se enciende al cambiar
};

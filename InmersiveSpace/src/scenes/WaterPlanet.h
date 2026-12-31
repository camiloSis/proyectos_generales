#pragma once

#include "core/ShaderMaterial.h"
#include "scenes/FlightScenario.h"
#include "world/Ocean.h"

// Planeta cubierto de agua. Cada cierto tiempo llega una ola gigante que arrastra a la nave
// si vuela bajo: se puede sobrevolar o dejar atrás con el turbo. Mientras tanto, en la
// Tierra pasan años.
class WaterPlanet : public FlightScenario {
public:
    explicit WaterPlanet(const ScenarioResources& resources);
    ~WaterPlanet() override;

    void travel(float warp, float dt) override;
    std::string status() const override;
    std::string message() const override { return message_; }
    double earthPace() const override;
    const char* help() const override { return "Shift: turbo    M: destinos    N: sonido    Esc: pausa"; }

protected:
    void steer(const InputState& input, float dt) override;
    void updatePlace(const InputState& input, float dt) override;
    void shiftPlace(Vector3 offset) override { ocean_.shift(offset); }
    void drawPlace(const Camera3D& view) override;
    Vector3 lightDirection() const override;
    float floorHeight(Vector3 position) const override { return ocean_.heightAt(position); }

private:
    void rideGiant(float surface, float dt);
    void touchWater(float surface, float dt);
    void warn();
    const char* giantBearing() const;

    Ocean ocean_;
    Mesh screen_{};
    ShaderMaterial sky_;
    std::string message_;
    float dragged_ = 0.0f;       // segundos que se sigue avisando del arrastre
    float passed_ = 0.0f;        // y de que la ola ya pasó
    float splashDelay_ = 0.0f;
    float lastAhead_ = 0.0f;
};

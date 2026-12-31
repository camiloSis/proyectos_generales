#pragma once

#include "core/ShaderMaterial.h"
#include "scenes/FlightScenario.h"
#include "world/FrozenClouds.h"
#include "world/Snowfall.h"
#include "world/Terrain.h"

// Planeta helado: montañas y glaciares sin fin, nubes de hielo macizo, niebla y nieve. El suelo
// y las nubes son sólidos: despacio se aterriza, rápido se choca.
class IcePlanet : public FlightScenario {
public:
    explicit IcePlanet(const ScenarioResources& resources);
    ~IcePlanet() override;

    void travel(float warp, float dt) override;
    float hull() const override { return hull_; }
    std::string status() const override;
    std::string message() const override { return message_; }
    const char* help() const override { return "Shift: turbo    M: destinos    N: sonido    Esc: pausa"; }

protected:
    void steer(const InputState& input, float dt) override;
    void updatePlace(const InputState& input, float dt) override;
    void shiftPlace(Vector3 offset) override;
    void drawPlace(const Camera3D& view) override;
    void drawOver(const Camera3D& view) override;
    Vector3 lightDirection() const override;
    float floorHeight(Vector3 position) const override { return terrain_.heightAt(position); }

private:
    void hitGround();
    void hitClouds();
    void collide(Vector3 normal, bool landable);
    void restart();
    void say(const char* text);

    Terrain terrain_;
    FrozenClouds clouds_;
    Snowfall snow_;
    Mesh screen_{};
    ShaderMaterial sky_;
    ShaderMaterial ice_;
    float hull_;
    float repairDelay_ = 0.0f;
    float landedTime_ = 100.0f;  // desde el último contacto suave
    std::string message_;
    float messageTime_ = 0.0f;
};

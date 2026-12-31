#pragma once

#include "core/ShaderMaterial.h"
#include "scenes/FlightScenario.h"
#include "world/TimeGrid.h"

// Representación artística de un teseracto: la misma habitación repetida sin fin, cada vez en
// otro instante. Todo se puede atravesar. La tecla E cambia el paso del tiempo.
class Tesseract : public FlightScenario {
public:
    explicit Tesseract(const ScenarioResources& resources);
    ~Tesseract() override;

    void travel(float warp, float dt) override;
    std::string status() const override;
    std::string message() const override { return message_; }
    const char* help() const override { return "E: paso del tiempo    Shift: turbo    M: destinos    N: sonido    Esc: pausa"; }

protected:
    void steer(const InputState& input, float dt) override;
    void updatePlace(const InputState& input, float dt) override;
    void shiftPlace(Vector3 offset) override { grid_.shift(offset); }
    void drawPlace(const Camera3D& view) override;
    Vector3 lightDirection() const override;

private:
    TimeGrid grid_;
    Mesh screen_{};
    ShaderMaterial abyss_;
    TimeGrid::Cell cell_{};  // en la que está la nave
    int pace_ = 0;           // índice del paso del tiempo
    std::string message_;
    float messageTime_ = 0.0f;
};

#pragma once

#include "scenes/FlightScenario.h"
#include "systems/HoleFlight.h"
#include "world/GravityLens.h"
#include "world/SkyPair.h"
#include "world/StarField.h"

// Agujero negro gigante con aspecto cinematográfico: disco fino con vetas, sin efecto
// Doppler. La tecla E lo activa. Si el destino pide giro, la R alterna entre el aspecto de la
// película (sin giro) y uno realista (con él, Doppler y un disco más caliente); la luz sigue la métrica de Kerr y
// las flechas lo cambian, y un toque de D muestra la sombra sin disco; si no, las mismas geodésicas que en los demás.
class Gargantua : public FlightScenario {
public:
    Gargantua(const ScenarioResources& resources, const SceneSpec& spec);

    void travel(float warp, float dt) override;
    std::string status() const override;
    std::string message() const override { return message_; }
    std::vector<ScenarioLabel> labels() const override;
    const char* help() const override;

protected:
    void steer(const InputState& input, float dt) override;
    void updatePlace(const InputState& input, float dt) override;
    void shiftPlace(Vector3 offset) override;
    void drawPlace(const Camera3D& view) override;
    Vector3 lightDirection() const override;
    float widening(float dt) override;
    Matrix shipShape() const override;

private:
    void setRealistic(bool realistic);
    void say(const char* text);
    float horizon() const;   // distancia del centro al horizonte, hacia la nave
    float distance() const;  // en radios del horizonte
    void setSpin(float spin);
    void updateGravity();
    void report(HoleFlight::Event event);

    std::unique_ptr<Skybox> sky_;
    GravityLens lens_;
    LensScene view_;
    StarField stars_;
    GravityField gravity_{1};
    HoleFlight flight_;
    Vector3 before_{};       // posición de la nave al empezar el cuadro
    bool wanted_ = false;    // Doppler pedido
    bool shadowView_ = false;  // giro máximo y sin disco, para ver aplanada la sombra
    bool realistic_ = false;
    float realSpin_ = 0.0f;    // el del modo realista
    float auPerRadius_ = 0.0f; // unidades astronómicas en un radio de Schwarzschild; 0: masa desconocida
    float usualSpin_ = 0.0f;   // al que vuelve al salir de esa vista
    float goal_ = -1.0f;       // giro al que va solo; negativo: ninguno
    float fov_ = 0.0f;
    float turned_ = 0.0f;    // ángulo que giró el borde interior del disco
    std::string message_;
    float messageTime_ = 0.0f;
};

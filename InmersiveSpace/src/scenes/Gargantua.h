#pragma once

#include "core/Config.h"
#include "scenes/FlightScenario.h"
#include "systems/FallingProbe.h"
#include "systems/HoleFlight.h"
#include "systems/PhysicalFall.h"
#include "world/Beacon.h"
#include "world/Ergosphere.h"
#include "world/GravityLens.h"
#include "world/Kerr.h"
#include "world/RingGate.h"
#include "world/SkyPair.h"
#include "world/SpaceFlow.h"
#include "world/StarField.h"

// Agujero negro gigante con aspecto cinematográfico: disco fino con vetas, sin efecto
// Doppler. La tecla E lo activa. Sin giro usa las mismas geodésicas que los demás agujeros, y con G
// se suelta una nave sonda que se ve frenar y apagarse sin cruzar el horizonte; con C
// se muestra el espacio cayendo como una cascada, y con P un diagrama de Penrose de la caída física de la nave. Si el destino pide
// giro, la luz sigue la métrica de Kerr: la R alterna entre el aspecto de la película (sin giro) y
// uno realista (con él, Doppler y un disco más caliente), las flechas lo cambian y un toque de D
// muestra la sombra sin disco. El espacio que gira arrastra la nave, y C muestra la ergosfera.
// Dentro está el anillo singular: cruzarlo lleva al antiverso, donde la gravedad repele, y tocarlo destruye la nave.
class Gargantua : public FlightScenario {
public:
    Gargantua(const ScenarioResources& resources, const SceneSpec& spec);

    void travel(float warp, float dt) override;
    std::string status() const override;
    std::string message() const override { return message_; }
    std::vector<ScenarioLabel> labels() const override;
    std::vector<ScenarioReadout> readouts() const override;
    void drawInstruments(const Fonts& fonts) const override;
    float hull() const override { return wrecked_ > 0.0f ? 0.0f : 100.0f; }
    std::optional<Vector3> aim() const override;
    const char* help() const override;

protected:
    void steer(const InputState& input, float dt) override;
    void updatePlace(const InputState& input, float dt) override;
    void shiftPlace(Vector3 offset) override;
    void drawPlace(const Camera3D& view) override;
    void drawOver(const Camera3D& view) override;
    Vector3 lightDirection() const override;
    float widening(float dt) override;
    Matrix shipShape() const override;
    bool shipShown() const override { return wrecked_ <= 0.0f; }

private:
    void setRealistic(bool realistic);
    void say(const char* text);
    float horizon() const;   // distancia del centro al horizonte, hacia la nave
    float distance() const;  // en radios del horizonte
    void setSpin(float spin);
    void updateGravity(float share = 1.0f);  // share: parte que no compensa el motor
    // Lo que el giro del agujero arrastra la nave en un cuadro.
    void dragShip(const InputState& input, float dt);
    kerr::Drag dragHere() const;
    // Vuelo en el antiverso.
    void steerBeyond(const InputState& input, float dt);
    void watchRing(float dt);
    void restart();
    float ringShown() const;  // aparece poco a poco dentro del horizonte
    bool cameraBeyond(Vector3 eye) const;
    float dragUnit() const { return 0.5f * view_.radius / config::kHoleLightSpeed; }  // segundos que dura M
    bool nearErgosphere() const;
    // Nave que cae según la relatividad, no con la gravedad del juego.
    void beginFall();
    void continueFall(const InputState& input, float dt);
    void endFall();
    void drawProbeView(const Fonts& fonts) const;
    void releaseProbe();
    void watchProbe(float dt);
    Vector3 probePosition() const;
    Beacon::Look probeLook() const;
    void report(HoleFlight::Event event);

    std::unique_ptr<Skybox> sky_;
    GravityLens lens_;
    LensScene view_;
    StarField stars_;
    GravityField gravity_{1};
    HoleFlight flight_;
    FallingProbe probe_;
    Beacon beacon_;
    SpaceFlow flow_;
    Ergosphere ergosphere_;
    std::unique_ptr<RingGate> ring_;  // solo con rotación
    std::unique_ptr<Skybox> antiSky_;
    bool beyond_ = false;      // la nave está en el antiverso
    float beyondLight_ = 0.0f; // de 0 a 1: la luz sobre la nave cambia poco a poco
    float arrival_ = 0.0f;     // distancia a la que llega la nave
    float wrecked_ = 0.0f;     // segundos que faltan para reiniciar
    float blackout_ = 0.0f;    // de 0 a 1
    float dragged_ = 0.0f;     // radianes por segundo que la lleva el espacio
    float spinning_ = 0.0f;    // los que gira en total, contando su propio movimiento
    bool inErgosphere_ = false;
    PhysicalFall fall_;
    Vector3 fallAxis_{};       // del centro hacia la nave que cae
    bool mapShown_ = false;
    Vector3 probeAxis_{};      // del centro hacia donde se soltó la sonda
    bool probeGone_ = false;   // ya se avisó de que se apagó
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

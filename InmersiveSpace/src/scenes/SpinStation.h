#pragma once

#include <memory>
#include <vector>

#include "scenes/Scenario.h"
#include "systems/SpinBall.h"
#include "world/Habitat.h"
#include "world/Skybox.h"

// Estación que gira, recorrida a pie. Se lanza una pelota y se compara su estela en el sistema
// que gira con la estación y en el inercial. Todo se calcula en el inercial.
class SpinStation : public Scenario {
public:
    explicit SpinStation(const SceneSpec& spec);

    void update(const InputState& input, float dt) override;
    void travel(float warp, float dt) override;
    void draw() override;

    const Ship& ship() const override { return ship_; }
    const Camera3D& camera() const override { return camera_; }
    bool piloting() const override { return false; }
    std::optional<Vector3> aim() const override;
    std::string status() const override;
    std::string message() const override { return message_; }
    std::vector<ScenarioLabel> labels() const override;
    std::vector<ScenarioReadout> readouts() const override;
    const char* help() const override {
        return "Clic: lanzar    E: giratoria o inercial    R: a pie o en el eje    Flechas: fuerza    Shift: correr    M: destinos";
    }

private:
    // Cámara respecto a la estación.
    struct Pose {
        Vector3 position;
        Quaternion turn;
        float fov;
    };
    void walk(const InputState& input, float dt);
    void lookAround(const InputState& input);
    void moveView(float dt);
    void placeCamera();
    void throwBall();
    void followBall(float dt);
    void say(const char* text);
    bool aloft() const { return fromAxis_ || inertial_; }
    Pose standing() const;
    Pose hanging() const;
    Vector3 heading() const;  // hacia donde mira quien está de pie, respecto a la estación
    void drawTrail() const;

    Ship ship_;  // quieta: aquí no se vuela
    Habitat habitat_;
    std::unique_ptr<Skybox> sky_;
    SpinBall ball_;
    std::vector<Vector3> trail_;
    Camera3D camera_{};

    double angle_ = 0.0;     // de la estación
    float time_ = 0.0f;
    Vector3 place_{};        // de los pies: arco, altura y eje
    Vector3 pace_{};
    float yaw_ = 0.0f, pitch_ = 0.0f;
    float throwSpeed_;
    bool inertial_ = false, fromAxis_ = false;
    bool holding_ = true;    // botón ya pulsado: un clic, un lanzamiento
    float rise_ = 0.0f;      // 0 a pie, 1 en el eje
    float tilt_ = 0.0f;      // giro de la vista del eje respecto a la estación
    float asideYaw_ = 0.0f, asidePitch_ = 0.0f;  // mirada desde el eje
    float widen_ = 0.0f;
    std::string message_;
    float messageTime_ = 0.0f;
};

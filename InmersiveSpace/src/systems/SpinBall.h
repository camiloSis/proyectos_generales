#pragma once

#include <vector>

#include "raylib.h"

// Pelota lanzada dentro de una estación que gira. En el aire solo tiene inercia: en el sistema
// inercial va recta. Los choques se resuelven en el sistema de la estación.
class SpinBall {
public:
    static constexpr float kRadius = 0.037f;  // la reglamentaria, en metros

    SpinBall();

    // Desde un punto y con una velocidad respecto a la estación, que está girada ese ángulo.
    void launch(Vector3 position, Vector3 velocity, double angle);
    // angle: el de la estación al empezar el paso.
    void update(double angle, float dt);

    bool thrown() const { return thrown_; }
    bool flying() const { return flying_; }  // sin haber tocado nada
    float flightTime() const { return flightTime_; }
    // Lo que mide cada observador, en m/s.
    float speedInside() const;
    float speedOutside() const;
    Vector3 position() const { return position_; }  // en el sistema inercial

    // La estela, hasta el primer choque, en ejes inerciales y con la estación en angle. spinning:
    // por dónde pasó respecto a la estación; si no, por dónde pasó en el espacio.
    void trail(std::vector<Vector3>& points, bool spinning, double angle) const;
    // Lo que se aparta la estela de una recta, vista desde dentro.
    float bend() const;

    // Choques desde la última llamada; el valor es la velocidad del golpe.
    float takeKnock();

private:
    struct Mark {
        Vector3 position;
        float angle;
    };
    void step(double angle, float dt);
    void roll(double angle, float dt);
    void mark(double angle);

    std::vector<Mark> marks_;  // tamaño fijo: al llenarse queda una de cada dos
    float markEvery_ = 0.0f, nextMark_ = 0.0f;
    Vector3 position_{}, velocity_{};  // en el sistema inercial
    // Rodando por el suelo: arco, altura y eje, en metros, respecto a la estación.
    Vector3 place_{}, pace_{};
    double angle_ = 0.0;
    float flightTime_ = 0.0f;
    float knock_ = 0.0f;
    bool thrown_ = false, flying_ = false, rolling_ = false;
};

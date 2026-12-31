#pragma once

#include "entities/Ship.h"
#include "raylib.h"

// Vuelo junto al horizonte de un agujero negro y dentro de él. Licencia de juego: al
// cruzarlo la gravedad se suspende y se puede salir. Distancias r en radios del horizonte.
class HoleFlight {
public:
    enum class Event { None, Entered, BackInside, BackOutside, GravityBack };

    // Verdadero desde que cruza el horizonte hasta que se aleja lo suficiente.
    bool active() const { return active_; }
    void reset() { active_ = false; }

    // Mueve la nave un cuadro con las reglas del lado en que está.
    void steer(Ship& ship, const InputState& input, const GravityField& gravity, Vector3 center, float radius, float dt) const;
    // Tras cruzar el horizonte por primera vez.
    Event enter(Ship& ship, Vector3 center, float radius);
    // Tras mover la nave, mientras active().
    // solid: el centro no se puede atravesar.
    Event settle(Ship& ship, Vector3 before, Vector3 center, float radius, float dt, bool solid = true);
    // Velocidad que da el motor a esa distancia, respecto a la normal.
    float pace(float r, float radius) const;

    // Junto al horizonte ningún motor del juego vencería la gravedad: encendido, rinde lo que haga
    // falta. Devuelve la parte de la atracción pull que sigue notándose.
    static float engineShare(const InputState& input, float pull);
    // Y frena la caída que llevaba la nave.
    static void grip(Ship& ship, const InputState& input, float share, float dt);

    static const char* message(Event event);
    // Cerca del centro la distancia de la cámara a la nave se encoge: así la vista no lo atraviesa.
    static Vector3 eye(Vector3 ship, Vector3 camera, float r);
    // Grados que se abre el campo de visión, contando el turbo.
    static float widening(float r, float turbo);
    // Cuánto se alarga la nave en un agujero donde la marea no la rompe.
    static float stretch(float r);

private:
    GravityField calm_{1};  // vacío
    bool active_ = false;
};

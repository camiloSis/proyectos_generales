#pragma once

#include "raylib.h"

class BodyPainter;
class Ship;

// Aspecto de la nave. Si falta assets/models/ship.obj dibuja una figura simple.
class ShipModel {
public:
    ShipModel();
    ~ShipModel();
    ShipModel(const ShipModel&) = delete;
    ShipModel& operator=(const ShipModel&) = delete;

    // deformation: estiramiento por marea; la identidad si no hay.
    void draw(const Ship& ship, Vector3 sunDirection, Matrix deformation) const;
    // La nave sola, en cualquier sitio y tamaño. seen: color y brillo con que llega su luz.
    void draw(Matrix transform, Vector3 sunDirection, Vector3 seen) const;
    void drawFlames(const Ship& ship, const BodyPainter& painter, float time) const;

private:
    Model model_{};
    Shader shader_{};
    int sunLocation_ = -1;
    int seenLocation_ = -1;
    bool loaded_ = false;
    bool lit_ = false;
};

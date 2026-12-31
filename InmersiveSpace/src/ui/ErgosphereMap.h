#pragma once

#include "raylib.h"
#include "world/Kerr.h"

class Fonts;

// Corte del agujero que gira por un plano que contiene su eje: horizonte, ergosfera y la nave.
class ErgosphereMap {
public:
    static constexpr float kWidth = 300.0f, kHeight = 222.0f;

    static void draw(const Fonts& fonts, Vector2 corner, float spin, const kerr::Drag& ship);
};

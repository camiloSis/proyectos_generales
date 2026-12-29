#pragma once

#include "core/ShaderMaterial.h"
#include "raylib.h"

// Lo que curva la luz en una escena y lo que se ve a través de ello.
struct LensScene {
    bool active = false;
    bool wormhole = false;
    Vector3 center{};
    float radius = 1.0f;  // horizonte o garganta

    bool disc = false;
    Vector3 discAxis{0.0f, 1.0f, 0.0f};
    Vector3 discSide{1.0f, 0.0f, 0.0f};
    float discInner = 3.0f;  // en radios
    float discOuter = 8.0f;
    Color color = WHITE;
    float halo = 0.0f;
    float discRate = 1.0f;      // radianes por segundo en el borde interior
    Vector3 hotSpot{};          // materia recién caída: posición respecto al centro, en radios
    float flare = 0.0f;         // y su brillo

    float starRadius = 0.0f;  // compañera; 0 si no hay
    Vector3 starPosition{};
    Color starColor = WHITE;
    float starCells = 9.0f;
    float starActivity = 0.3f;
    float starStretch = 1.0f;   // hacia el agujero

    bool otherSide = false;  // al cruzar un agujero de gusano se intercambian los cielos
    Vector3 frame[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
};

// Cruzar la garganta refleja la dirección radial de las coordenadas.
void reflectFrame(Vector3 (&frame)[3], Vector3 normal);

// Posición aparente de un punto cuya luz pasa junto a un agujero negro (lente
// delgada, imagen principal). shadow: radio de Schwarzschild; 0 no cambia nada.
Vector3 apparentPosition(Vector3 point, Vector3 eye, Vector3 center, float shadow);

// Fondo completo de la escena trazado con geodésicas. Escribe profundidad para
// que lo demás se dibuje después con normalidad.
class GravityLens {
public:
    GravityLens();
    ~GravityLens();
    GravityLens(const GravityLens&) = delete;
    GravityLens& operator=(const GravityLens&) = delete;

    bool ready() const { return hole_.ready() && wormhole_.ready(); }
    // here y there: cubemaps de cada lado.
    void draw(const Camera3D& camera, const LensScene& scene, Texture2D here, Texture2D there, float time) const;

private:
    Mesh screen_{};
    ShaderMaterial hole_;
    ShaderMaterial wormhole_;
};

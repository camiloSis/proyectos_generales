#pragma once

#include <memory>

#include "core/ShaderMaterial.h"
#include "raylib.h"

// Lo que curva la luz en una escena y lo que se ve a través de ello.
struct LensScene {
    bool active = false;
    bool wormhole = false;
    Vector3 center{};
    Vector3 eye{};        // desde dónde se traza; suele ser la cámara
    float radius = 1.0f;  // horizonte o garganta

    bool disc = false;
    Vector3 discAxis{0.0f, 1.0f, 0.0f};
    Vector3 discSide{1.0f, 0.0f, 0.0f};
    float discInner = 3.0f;  // en radios
    float discOuter = 8.0f;
    Color color = WHITE;
    float halo = 0.0f;
    bool white = false;         // agujero blanco: la sombra es luz que sale
    bool cinematic = false;     // vetas finas y color según la distancia, no según el calor
    float doppler = 1.0f;       // 0: el disco se ve igual por los dos lados
    float discRate = 1.0f;      // radianes por segundo en el borde interior
    bool rotating = false;      // trazar con la métrica de Kerr; el eje es el del disco
    float spin = 0.0f;          // de 0 a kerr::kMaxSpin
    float heat = 0.0f;          // solo con rotación: 1 colorea el disco según su temperatura
    float hottest = 4500.0f;    // kelvin en el borde interior
    float discShown = 1.0f;     // solo con rotación: 0 quita el disco
    Vector3 hotSpot{};          // materia recién caída: posición respecto al centro, en radios
    float flare = 0.0f;         // y su brillo

    float starRadius = 0.0f;  // compañera; 0 si no hay
    Vector3 starPosition{};
    Color starColor = WHITE;
    float starCells = 9.0f;
    float starActivity = 0.3f;
    float starStretch = 1.0f;   // hacia el agujero

    bool backdrop = false;   // solo con rotación: pinta el fondo sin escribir profundidad
    // Solo con rotación: el antiverso tapará lo que se vea de él desde la cámara, que está allí o no.
    bool covered = false, beyond = false;
    // Solo con rotación, la mirada sale del otro lado del anillo singular.
    bool otherSide = false;  // al cruzar un agujero de gusano se intercambian los cielos
    Vector3 frame[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
};

// Cruzar la garganta refleja la dirección radial de las coordenadas.
void reflectFrame(Vector3 (&frame)[3], Vector3 normal);

// Posición aparente de un punto cuya luz pasa junto a un agujero negro (lente
// delgada, imagen principal). shadow: radio de Schwarzschild; 0 no cambia nada.
Vector3 apparentPosition(Vector3 point, Vector3 eye, Vector3 center, float shadow);

// Observador a esa distancia, en radios: 1 quieto (desde 5), 0 en caída libre (hasta 1).
// Quieto no se puede llegar al horizonte: la sombra taparía todo el cielo.
float stillnessAt(float distance);

// Desde dónde se traza un agujero de gusano. La cámara va detrás de la nave; junto a la
// garganta se acerca a ella hasta coincidir: así las dos cruzan a la vez y la imagen no salta.
Vector3 wormholeEye(Vector3 ship, Vector3 camera, Vector3 center, float radius);

// Ejecuta en toda la pantalla un shader que use lens.vs y lens.glsl.
void drawLensScreen(const ShaderMaterial& material, const Mesh& screen, const Camera3D& camera, float radius);

// Fondo completo de la escena trazado con geodésicas. Escribe profundidad para
// que lo demás se dibuje después con normalidad.
class GravityLens {
public:
    // rotating: carga también el trazador de agujeros con rotación.
    explicit GravityLens(bool rotating = false);
    ~GravityLens();
    GravityLens(const GravityLens&) = delete;
    GravityLens& operator=(const GravityLens&) = delete;

    bool ready() const { return hole_.ready() && wormhole_.ready(); }
    bool canRotate() const { return kerr_ != nullptr && kerr_->ready(); }
    // here y there: cubemaps de cada lado.
    void draw(const Camera3D& camera, const LensScene& scene, Texture2D here, Texture2D there, float time) const;

private:
    void drawRotating(const Camera3D& camera, const LensScene& scene, Texture2D sky, float time) const;

    Mesh screen_{};
    ShaderMaterial hole_;
    ShaderMaterial wormhole_;
    std::unique_ptr<ShaderMaterial> kerr_;
};

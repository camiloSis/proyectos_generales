#pragma once

#include <vector>

#include "core/ShaderMaterial.h"
#include "raylib.h"

// Mar sin fin: olas de Gerstner y, cada cierto tiempo, una ola gigante. La rejilla sigue a la
// cámara y es más fina cerca de ella.
class Ocean {
public:
    explicit Ocean(unsigned int seed);
    ~Ocean();
    Ocean(const Ocean&) = delete;
    Ocean& operator=(const Ocean&) = delete;

    // A la escala de la nave (config::kMetersPerUnit), de 1050 a 1380 m según el tramo de cresta.
    static constexpr float kGiantHeight = 640.0f;
    static constexpr float kGiantSpeed = 150.0f;
    static constexpr float kGiantSpacing = 16000.0f;  // entre una y la siguiente

    void update(float dt);
    // Recentra el origen: el agua no se mueve respecto a la nave.
    void shift(Vector3 offset);
    // Desliza el mar bajo la nave.
    void slide(Vector3 offset);

    float level() const { return level_; }
    // Altura de la superficie en la vertical de ese punto.
    float heightAt(Vector3 position) const;
    // De 0, mar normal, a 1, en la cresta de la ola gigante.
    float swellAt(Vector3 position) const;
    // Lo que le falta a la cresta para llegar; negativo si ya pasó.
    float giantAhead(Vector3 position) const;
    Vector3 giantDirection() const;
    // Altura de la cresta en el tramo que pasará por ese punto.
    float giantHeightNear(Vector3 position) const;
    // Coloca la próxima ola a esa distancia de un punto.
    void placeGiant(Vector3 position, float ahead);

    void draw(const Camera3D& view, Vector3 sun, float time) const;

private:
    struct Wave {
        Vector2 direction;
        float amplitude;
        float length;
        double phase;
    };
    struct Point {
        Vector3 moved;
        float swell;
    };
    Point waterAt(float x, float z) const;
    Point surfaceUnder(Vector3 position) const;
    void advancePhases(double x, double z, double dt);

    Mesh grid_{};
    ShaderMaterial water_;
    std::vector<Wave> waves_;
    float level_ = 0.0f;
    double giant_ = 0.0;  // posición de la cresta: se suma a la coordenada en su dirección
    double sway_ = 0.0;
    double originX_ = 0.0;
    double originZ_ = 0.0;
};

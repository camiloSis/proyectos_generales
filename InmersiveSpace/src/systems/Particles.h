#pragma once

#include <random>
#include <vector>

#include "raylib.h"

// Reserva fija de partículas luminosas. Si se llena, reemplaza las más antiguas.
class Particles {
public:
    Particles(int capacity, unsigned int seed);
    ~Particles();
    Particles(const Particles&) = delete;
    Particles& operator=(const Particles&) = delete;

    // Estallido esférico; scale es aproximadamente el radio de lo que explota.
    void explode(Vector3 position, float scale, int count, Color color);
    // Una chispa de propulsor.
    void exhaust(Vector3 position, Vector3 velocity, float size, Color color);
    void update(float dt);
    void shift(Vector3 offset);
    // Alrededor de un eje que pasa por center.
    void turn(Vector3 center, Vector3 axis, float angle);
    void clear();
    void draw(const Camera3D& camera) const;

private:
    struct Particle {
        Vector3 position;
        Vector3 velocity;
        Color color;
        float size;
        float life;  // segundos restantes; <= 0 está libre
        float maxLife;
    };

    std::vector<Particle> pool_;
    Texture2D dot_{};
    std::size_t next_ = 0;
    std::mt19937 rng_;
};

#pragma once

#include <vector>

#include "raylib.h"

struct Projectile {
    Vector3 position{};
    Vector3 previous{};  // para revisar el recorrido completo del cuadro
    Vector3 velocity{};
    float life = 0.0f;   // segundos restantes; <= 0 está libre

    bool active() const { return life > 0.0f; }
};

// Reserva fija de disparos: no pide memoria durante la partida.
class ProjectilePool {
public:
    explicit ProjectilePool(int capacity);

    void fire(Vector3 position, Vector3 velocity, float life);
    void update(float dt);
    void shift(Vector3 offset);
    void clear();
    void draw(const Camera3D& camera) const;

    std::vector<Projectile>& all() { return pool_; }

private:
    std::vector<Projectile> pool_;
    std::size_t next_ = 0;
};

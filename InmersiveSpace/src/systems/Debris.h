#pragma once

#include <random>
#include <vector>

#include "raylib.h"
#include "systems/Gravity.h"

// Región donde los restos rozan entre sí y se asientan en un disco.
struct DiscZone {
    Attractor center;
    Vector3 axis{0.0f, 1.0f, 0.0f};
    float outer = 0.0f;  // 0: no hay roce
    Color hot = WHITE;   // color cerca del centro
};

// Materia arrancada por las mareas: cada grano sigue la gravedad por su cuenta,
// y por eso un cuerpo roto se alarga en una corriente. Reserva fija.
class Debris {
public:
    Debris(int capacity, unsigned int seed);
    ~Debris();
    Debris(const Debris&) = delete;
    Debris& operator=(const Debris&) = delete;

    // Reparte los granos a lo largo de axis, como quedó el cuerpo estirado.
    void shatter(Vector3 position, Vector3 velocity, Vector3 axis, float halfLength, float width, int count);
    void emit(Vector3 position, Vector3 velocity, float size, Color color);
    // Devuelve cuántos granos cayeron al centro.
    int update(float dt, const GravityField& gravity, const DiscZone& zone);
    void shift(Vector3 offset);
    void clear();
    void draw(const Camera3D& camera, const DiscZone& zone, Vector4 lens) const;
    int active() const;

private:
    struct Grain {
        Vector3 position{};
        Vector3 velocity{};
        float size = 1.0f;
        float life = 0.0f;
        Color color = WHITE;
    };

    std::vector<Grain> pool_;
    std::size_t next_ = 0;
    Texture2D dot_{};
    std::mt19937 rng_;
};

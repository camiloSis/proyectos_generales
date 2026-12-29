#pragma once

#include <array>

#include "core/ShaderMaterial.h"
#include "raylib.h"

// Superficies de planeta disponibles. Las siete primeras se usan también en
// el espacio profundo; las demás imitan mundos del sistema solar.
enum class Surface {
    Ocean, Desert, Moon, Ice, WarmGas, BlueGas, Lava, Venus, Mars, Jupiter, Saturn, Uranus, Neptune, Count
};

// Dibuja los cuerpos celestes. Guarda una sola copia de mallas, texturas y shaders.
class BodyPainter {
public:
    explicit BodyPainter(unsigned int seed);
    ~BodyPainter();
    BodyPainter(const BodyPainter&) = delete;
    BodyPainter& operator=(const BodyPainter&) = delete;

    // Una vez por cuadro, antes de dibujar.
    void begin(const Camera3D& camera, float time);

    void planet(Vector3 position, float radius, Quaternion rotation, Surface surface, Vector3 sunDirection,
                float opacity) const;
    void atmosphere(Vector3 position, float radius, Surface surface, Vector3 sunDirection, float opacity) const;
    void star(Vector3 position, float radius, float spin, Color color, float cells, float activity) const;
    void sphere(Vector3 position, float radius, Color color) const;  // color plano

    void planetRings(Vector3 position, Quaternion tilt, float planetRadius, Color color, Vector3 sunDirection) const;
    void pulsarWind(Vector3 position, Quaternion tilt, float inner, float outer, Color color) const;

    // Haces entre beginBeams y endBeams. knots: 0 haz limpio, 1 chorro turbulento.
    void beginBeams() const;
    void beam(Vector3 start, Vector3 direction, float length, float widthStart, float widthEnd, Color color,
              int knots) const;
    void line(Vector3 start, Vector3 end, float halfWidth, Color color) const;
    void endBeams() const;

private:
    void disc(Vector3 position, Quaternion tilt, float inner, float outer, Color color, int mode) const;

    Mesh sphere_{};
    Mesh plane_{};
    ShaderMaterial planet_;
    ShaderMaterial atmosphere_;
    ShaderMaterial star_;
    ShaderMaterial disc_;
    ShaderMaterial plain_;
    Shader beam_{};
    int beamTime_ = -1;
    std::array<Texture2D, static_cast<std::size_t>(Surface::Count)> textures_{};
    Vector3 eye_{};
    float time_ = 0.0f;
};

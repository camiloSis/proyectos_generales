#pragma once
#include "Parametros.h"

struct Vec3 {
    float x = 0, y = 0, z = 0;
};

inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator*(float k, Vec3 v) { return {k * v.x, k * v.y, k * v.z}; }

// r+, o 0 si no hay horizonte. Repite la cuenta de kerr.glsl: la cámara la necesita para no entrar.
float radioHorizonte(float giro, float carga);

// Cámara libre. El eje de giro del agujero, +z, siempre queda arriba.
class Camara {
public:
    // La pone donde dicen los parámetros.
    void colocar(const Parametros& parametros);
    // Lo contrario: escribe en ellos dónde está.
    void anotar(Parametros& parametros) const;

    void girar(float derecha, float arriba);  // radianes
    // Cada valor va de -1 a 1. La velocidad es proporcional a lo que falta para el horizonte: de lejos
    // se avanza rápido y de cerca con cuidado.
    void mover(float adelante, float derecha, float arriba, float segundos, const Parametros& parametros);
    void cambiarVelocidad(float muescas);
    // Si cambió el giro o la carga, el horizonte pudo alcanzarla.
    void alejarDelHorizonte(const Parametros& parametros);

    Vec3 posicion() const { return posicion_; }
    Vec3 frente() const;
    Vec3 derecha() const;
    Vec3 arriba() const;
    float distancia() const;        // al centro
    float radio(float giro) const;  // r de Kerr-Schild

private:
    Vec3 posicion_{0, -30, 0};
    float rumbo_ = 0;     // alrededor de z
    float cabeceo_ = 0;   // hacia arriba
    float velocidad_ = 0.5f;  // fracción de la distancia libre por segundo
};

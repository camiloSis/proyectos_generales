#pragma once

#include "Recursos.h"
#include "raylib.h"

// Desde dónde y hacia dónde se mira. Posición en radios de Schwarzschild.
struct Vista {
    Vector3 posicion{0.0f, 0.0f, 20.0f};
    Vector3 derecha{1.0f, 0.0f, 0.0f};
    Vector3 arriba{0.0f, 1.0f, 0.0f};
    Vector3 frente{0.0f, 0.0f, -1.0f};
    float campoVertical = 70.0f;  // grados
    bool estatico = false;        // observador quieto en vez de en caída
    bool disco = true;
    bool doppler = true;
    // Modo cinematográfico.
    bool cine = false;
    float quietud = 0.0f;         // 0: en caída; 1: quieto. Solo fuera del horizonte
    Vector3 giroEstela{};         // giro de la cámara que abarca cada estela, en radianes
    Vector3 avanceEstela{};       // sentido del movimiento, por el largo de la estela
    float tiempo = 0.0f;          // en r_s/c
};

struct Calidad {
    const char* nombre;
    float escala;  // de la resolución de la ventana
    int pasos;     // máximo por rayo
    float giro;    // paso máximo en phi, radianes
};

inline constexpr Calidad kCalidades[] = {
    {"media resolución", 0.5f, 160, 0.20f},
    {"dos tercios", 0.67f, 220, 0.16f},
    {"completa", 1.0f, 360, 0.10f},
};

// Shader que sigue un rayo de luz por píxel.
class Trazador {
public:
    // Qué escribe el shader. La imagen es HDR lineal.
    enum class Salida { Imagen = 0, Direccion = 1, Cruces = 2 };  // Cruces: r y g de los dos primeros

    Trazador();
    ~Trazador();
    Trazador(const Trazador&) = delete;
    Trazador& operator=(const Trazador&) = delete;

    bool listo() const { return shader_.id != 0 && cielo_.textura() != 0; }
    void dibujar(const Vista& vista, const Calidad& calidad, const RenderTexture2D& destino,
                 Salida salida = Salida::Imagen) const;

private:
    void entero(const char* nombre, int valor) const;
    void real(const char* nombre, float valor) const;
    void vector(const char* nombre, Vector3 valor) const;

    Shader shader_{};
    Cielo cielo_;
};

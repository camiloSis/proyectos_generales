#pragma once

#include <algorithm>

#include "Recursos.h"
#include "raylib.h"

// De 0 a 1 entre a y b, sin esquinas.
inline float suave(float a, float b, float x) {
    const float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Desde dónde y hacia dónde se mira. Posición en radios de Schwarzschild; disco en y = 0.
struct Mirada {
    Vector3 posicion{0.0f, 0.0f, 20.0f};
    Vector3 derecha{1.0f, 0.0f, 0.0f};
    Vector3 arriba{0.0f, 1.0f, 0.0f};
    Vector3 frente{0.0f, 0.0f, -1.0f};
    float campoVertical = 80.0f;  // grados
    bool quieto = false;          // o en caída libre
};

// Lo que se puede activar o no.
struct Ajustes {
    float lente = 1.0f;  // de 0 a 1
    bool disco = true;
    float tiempo = 0.0f;  // del disco, en r_s/c
};

// Imagen en pantalla con sus texturas de trabajo.
class Toma {
public:
    Toma() = default;
    ~Toma();
    Toma(const Toma&) = delete;
    Toma& operator=(const Toma&) = delete;

    void ajustar(int ancho, int alto);
    const RenderTexture2D& imagen() const { return imagen_; }
    void pintar(float x, float y) const;

private:
    friend class Trazador;
    void liberar();

    RenderTexture2D escena_{};      // HDR lineal
    RenderTexture2D cercano_[2]{};  // resplandor: un cuarto y un dieciseisavo
    RenderTexture2D lejano_[2]{};
    RenderTexture2D imagen_{};      // la definitiva
};

// Sigue un rayo de luz por píxel. Copia reducida del prototipo agujero_negro.
class Trazador {
public:
    Trazador();
    ~Trazador();
    Trazador(const Trazador&) = delete;
    Trazador& operator=(const Trazador&) = delete;

    bool listo() const;
    void dibujar(const Mirada& mirada, const Ajustes& ajustes, Toma& toma) const;
    // Dirección final de cada rayo; alfa dice si escapa. Para validar.
    void direcciones(const Mirada& mirada, const Ajustes& ajustes, const RenderTexture2D& destino) const;

private:
    void trazar(const Mirada& mirada, const Ajustes& ajustes, const RenderTexture2D& destino, int salida, int pasos, float giro) const;
    void desenfocar(const RenderTexture2D* par, int veces) const;

    Shader agujero_{}, brillo_{}, desenfoque_{}, composicion_{};
    Cielo cielo_;
};

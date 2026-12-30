#pragma once

#include "raylib.h"

// Resplandor (bloom) y compresión del brillo: de la escena HDR a la pantalla.
// En el modo cinematográfico: resplandor intenso en seis resoluciones y curva ACES.
class Posproceso {
public:
    Posproceso();
    ~Posproceso();
    Posproceso(const Posproceso&) = delete;
    Posproceso& operator=(const Posproceso&) = delete;

    bool listo() const { return listo_; }
    // Calcula el resplandor. Llamar antes de dibujar en la pantalla.
    void preparar(const Texture2D& escena, int ancho, int alto, bool cine);
    // Pinta el resultado en el destino activo.
    void componer(const Texture2D& escena, int ancho, int alto, bool cine) const;

private:
    void desenfocar(RenderTexture2D* par, int veces) const;
    void resplandorCine(const Texture2D& escena);
    void crear(int ancho, int alto);
    void liberar();

    static constexpr int kNiveles = 6;

    Shader brillo_{}, desenfoque_{}, composicion_{}, reducir_{}, ampliar_{};
    RenderTexture2D cercano_[2]{};  // un cuarto de la ventana
    RenderTexture2D lejano_[2]{};   // un dieciseisavo: halo amplio
    RenderTexture2D baja_[kNiveles]{};  // de media ventana hacia abajo
    RenderTexture2D sube_[kNiveles - 1]{};
    int ancho_ = 0, alto_ = 0;
    bool listo_ = false;
};

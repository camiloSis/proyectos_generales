#pragma once

#include "Interfaz.h"
#include "Observador.h"
#include "Trazador.h"

// Lo que ve el observador lejano. La sonda brilla con luz propia; aquí llega corrida al rojo y
// cada vez más débil. Debajo, g y el brillo según lo que le falta para el horizonte.
class VistaLejana {
public:
    // Dibuja la escena en su textura; antes de empezar el cuadro.
    void preparar(const Trazador& trazador, const Observador& observador, const Ajustes& ajustes, Rectangle zona);
    void dibujar(const Interfaz& interfaz, const Observador& observador, const Ajustes& ajustes, Rectangle zona) const;

private:
    void dibujarGrafica(const Interfaz& interfaz, const Observador& observador, Rectangle zona) const;

    Toma toma_;
    Vector2 sonda_{};  // dónde queda en la imagen
};

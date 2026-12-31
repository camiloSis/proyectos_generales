#pragma once

#include "Interfaz.h"
#include "Sonda.h"

// Vista didáctica de lado: la sonda de cerca, con la marea que sufre, y debajo su camino hasta el
// agujero en escala logarítmica. El agujero queda a la derecha.
class VistaLateral {
public:
    void reiniciar();
    void actualizar(const Sonda& sonda, float dt);
    void dibujar(const Interfaz& interfaz, const Sonda& sonda, Rectangle zona) const;

private:
    void dibujarSonda(const Interfaz& interfaz, const Sonda& sonda, Rectangle zona) const;
    void dibujarMarea(const Interfaz& interfaz, const Sonda& sonda, Rectangle zona, float escala) const;
    void dibujarCamino(const Interfaz& interfaz, const Sonda& sonda, Rectangle zona) const;

    double ancho_ = 3.4;    // metros que caben a lo ancho
    double cesion_ = 0.0;   // deformación elástica dibujada en la sonda entera
};

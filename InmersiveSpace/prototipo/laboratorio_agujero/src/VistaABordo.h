#pragma once

#include "Interfaz.h"
#include "Sonda.h"
#include "Trazador.h"

// Lo que ve una cámara que cae con la sonda, a la vez hacia el agujero y hacia atrás. La luz del
// cielo llega aberrada y corrida: al azul de frente y al rojo por detrás.
class VistaABordo {
public:
    void preparar(const Trazador& trazador, const Sonda& sonda, Ajustes ajustes, Rectangle zona);
    void dibujar(const Interfaz& interfaz, const Sonda& sonda, const Ajustes& ajustes, Rectangle zona) const;

    // Dirección desde la que cae: por encima del plano del disco, para no atravesarlo.
    static Vector3 origen();
    static Mirada mirada(Vector3 afuera, float r, bool atras);

private:
    Toma tomas_[2];  // de frente y hacia atrás
};

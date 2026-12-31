#pragma once

#include "Sonda.h"

// Quien mira la caída quieto y muy lejos, en línea con ella. Entre dos destellos separados dtau
// en la sonda recibe dt = dtau / (1 - beta), corridos a g = 1 - beta y g^4 veces menos brillantes.
// Con q = sqrt(r / r_s) eso se integra exacto: t = -(2 r_s / c) (q³/3 + q²/2 + q + ln(q - 1)).
class Observador {
public:
    void reiniciar(const fisica::Agujero& agujero, double umbral);
    // Avanza el reloj del observador, en segundos.
    void avanzar(double dt);

    double reloj() const { return reloj_; }
    // Lo que ve ahora: la sonda como era al emitir la luz que le llega.
    const Sonda& vista() const { return vista_; }
    double altura() const { return altura_; }  // r / r_s - 1: nunca llega a cero
    double g() const;
    double brillo() const;  // g^4
    // Ritmo natural de lo que ve, en segundos: el de la caída y, al final, el del apagado.
    double escalaDeTiempo() const;

    // Hora a la que verá pasar la sonda por esa distancia; infinita desde el horizonte.
    double llegada(double r) const;
    static double corrimiento(const fisica::Agujero& a, double r) { return 1.0 - fisica::beta(a, r); }

private:
    Sonda vista_;
    double reloj_ = 0.0;
    double w_ = 0.0;       // ln(q - 1): conserva la precisión junto al horizonte
    double fase_ = 0.0;    // de la primitiva, al empezar
    double altura_ = 1.0;
};

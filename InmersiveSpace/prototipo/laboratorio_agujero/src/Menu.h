#pragma once

#include "Interfaz.h"

enum class Vista { ABordo, Lejana, Lateral, Dividida, Total };

// Lo que se elige antes de soltar la sonda.
struct Eleccion {
    double masa = 10.0;  // en soles
    Vista vista = Vista::Dividida;
    bool lente = true, disco = true;
};

// Menú principal, a pantalla completa.
class Menu {
public:
    enum class Accion { Nada, Empezar, Continuar, Salir };

    // umbral de rotura, en g: con él se anuncia qué pasará. masaEnCurso: la de la
    // caída que se puede retomar, o 0.
    Accion dibujar(const Interfaz& interfaz, Eleccion& eleccion, double umbral, double masaEnCurso) const;
};

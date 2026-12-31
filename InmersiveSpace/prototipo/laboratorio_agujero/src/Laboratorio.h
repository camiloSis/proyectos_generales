#pragma once

#include "Interfaz.h"
#include "Menu.h"
#include "Observador.h"
#include "Sonda.h"
#include "Trazador.h"
#include "VistaABordo.h"
#include "VistaLateral.h"
#include "VistaLejana.h"

// La demo: controles, ritmo del tiempo e instrumentos.
class Laboratorio {
public:
    explicit Laboratorio(const Trazador& trazador);
    void ejecutar();
    // Para capturas: prepara la caída y la lleva hasta esa distancia.
    void preparar(double masa, double umbral, double r, Vista vista, bool lente, bool disco);
    // Las escenas que van en textura, antes de empezar el cuadro.
    void dibujarEscenas();
    void dibujar();
    void abrirMenu();

private:
    void leerTeclas(float dt);
    void actualizar(float dt);
    void reiniciar();
    void cambiarRitmo();
    void dibujarMenu();
    void dibujarPanel(Rectangle area);
    double ritmo() const;  // segundos de la sonda por cada uno de pantalla
    double ritmoLejano() const;  // y los del observador
    // Parte de la pantalla de una vista; vacía si no se muestra.
    Rectangle zona(Vista vista) const;
    Ajustes ajustes(bool lejos) const;

    const Trazador& trazador_;
    Interfaz interfaz_;
    Sonda sonda_;
    Observador observador_;
    VistaLateral lateral_;
    VistaLejana lejana_;
    VistaABordo aBordo_;
    Vista vista_ = Vista::Dividida;
    bool lente_ = true, disco_ = true;
    float lenteVisible_ = 1.0f;       // cambia poco a poco
    double giroDisco_[2]{};           // a bordo y lejos, en r_s/c
    double masa_ = fisica::kMasaMinima;
    double umbral_ = 10.0;
    double ritmoManual_ = 0.01;
    double rapidez_ = 1.0;   // en automático, multiplica el ritmo
    bool automatico_ = true;
    bool pausa_ = false;
    Menu menu_;
    Eleccion eleccion_;
    bool enMenu_ = false, empezada_ = false, salir_ = false;
    bool menuNuevo_ = false;  // recién abierto: aún no atiende las teclas
};

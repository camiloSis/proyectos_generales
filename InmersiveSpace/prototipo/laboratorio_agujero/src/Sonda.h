#pragma once

#include <vector>

#include "Fisica.h"

enum class Estado { Entera, Estirandose, Rota, Dentro };

// Cuerpo alargado que cae de punta. Mientras resiste es rígido; donde la marea entre los extremos
// de un trozo supera el umbral, ese trozo se parte en dos. Cada fragmento cae libremente: su
// separación del centro de la sonda sigue la desviación geodésica.
class Sonda {
public:
    static constexpr double kLongitud = 2.0;  // metros
    static constexpr double kAncho = 0.3;
    static constexpr int kSegmentos = 32;     // potencia de dos: se parte por mitades
    static constexpr double kFinal = 0.02;    // en r_s: más adentro la aproximación deja de valer

    // Tramo de segmentos consecutivos que siguen unidos.
    struct Trozo {
        int primero = 0, cantidad = kSegmentos;
        double x = 0.0, v = 0.0;      // centro, hacia el agujero, respecto al de la sonda
        // Solo un segmento suelto cede: a lo largo y a lo ancho, respecto a su tamaño.
        double largo = 1.0, vLargo = 0.0;
        double ancho = 1.0, vAncho = 0.0;

        double longitud() const { return kLongitud * cantidad / kSegmentos; }
    };

    Sonda() { trozos_.reserve(kSegmentos); }

    // umbral: en g.
    void reiniciar(const fisica::Agujero& agujero, double umbral);
    void ponerUmbral(double g) { umbral_ = g; }
    // Avanza tiempo propio, en segundos.
    void avanzar(double dtau);

    const fisica::Agujero& agujero() const { return agujero_; }
    const std::vector<Trozo>& trozos() const { return trozos_; }
    double r() const { return fisica::distancia(agujero_, restante_); }
    double inicio() const { return inicio_; }
    double reloj() const { return reloj_; }
    double restante() const { return restante_; }  // hasta r = 0
    double umbral() const { return umbral_; }
    bool terminada() const { return r() <= kFinal * agujero_.radio() * 1.000001; }

    // Diferencia de aceleración entre los extremos de la sonda original, o de un trozo; en g.
    double marea() const { return marea(kLongitud); }
    double marea(double longitud) const;
    // Dónde se rompería con el umbral actual, y dónde lo hizo; 0 si aún no.
    double roturaPrevista() const { return fisica::radioRotura(agujero_, kLongitud, umbral_ * fisica::kGravedad); }
    double rotura() const { return rotura_; }
    double extension() const;  // de punta a punta
    Estado estado() const;

private:
    void paso(double h);
    void partir();

    fisica::Agujero agujero_;
    std::vector<Trozo> trozos_;
    double umbral_ = 10.0;
    double inicio_ = 1.0;
    double restante_ = 1.0;
    double reloj_ = 0.0;
    double rotura_ = 0.0;
};

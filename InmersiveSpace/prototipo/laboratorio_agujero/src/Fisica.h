#pragma once

#include <cmath>

// Agujero negro de Schwarzschild y caída radial desde el reposo en el infinito.
// Todo en unidades del SI.
namespace fisica {

inline constexpr double kLuz = 299792458.0;
inline constexpr double kGMSol = 1.32712440018e20;
inline constexpr double kGravedad = 9.80665;  // un g
inline constexpr double kMasaMinima = 10.0, kMasaMaxima = 4.3e6;  // en soles

struct Agujero {
    double masa = kMasaMinima;  // en soles

    double gm() const { return kGMSol * masa; }
    double radio() const { return 2.0 * gm() / (kLuz * kLuz); }  // r_s
};

// Velocidad de caída, respecto a la de la luz: dr/dtau = -beta c.
inline double beta(const Agujero& a, double r) { return std::sqrt(a.radio() / r); }

// Tiempo propio que falta para llegar a r = 0, y al revés.
inline double tiempoRestante(const Agujero& a, double r) {
    return 2.0 / 3.0 * r * std::sqrt(r / a.radio()) / kLuz;
}
inline double distancia(const Agujero& a, double restante) {
    return std::cbrt(2.25 * a.radio() * kLuz * kLuz * restante * restante);
}

// Desviación geodésica: aceleración relativa por cada metro de separación.
inline double mareaRadial(const Agujero& a, double r) { return 2.0 * a.gm() / (r * r * r); }
inline double mareaLateral(const Agujero& a, double r) { return -a.gm() / (r * r * r); }

// Donde la diferencia entre los extremos de algo de esa longitud llega al umbral, en m/s².
inline double radioRotura(const Agujero& a, double longitud, double umbral) {
    return std::cbrt(2.0 * a.gm() * longitud / umbral);
}

// Lo que sigue, con r en radios de Schwarzschild; ángulos desde el centro del agujero.

// Radio angular de la sombra para quien cae: el rayo crítico cumple r s = b_c (1 + beta c), con
// b_c = 3 sqrt(3) / 2. Vale también dentro del horizonte.
inline double sombraEnCaida(double r) {
    const double b = 2.598076211353316, w = std::sqrt(1.0 / r);
    const double a = b * b * w * w + r * r;
    const double raiz = std::sqrt(std::fmax(0.0, b * b * b * b * w * w - a * (b * b - r * r)));
    return std::acos(-(-b * b * w + (r > 1.5 ? -raiz : raiz)) / a);
}

// Sin lente, una bola de radio 1: la vista de quien está quieto, con la aberración de la caída.
inline double bolaEnCaida(double r) {
    const double w = std::sqrt(1.0 / r), c = std::sqrt(1.0 - 1.0 / (r * r));
    return std::acos((c + w) / (1.0 + w * c));
}

}  // namespace fisica

#pragma once

#include <algorithm>
#include <cmath>

// Unidades: c = 1, radio de Schwarzschild = 1, agujero en el origen.
namespace fisica {

inline constexpr double kMasaSolar = 4.3e6;
// 2GM/c^3 del Sol = 9,8510e-6 s.
inline constexpr double kSegundosPorUnidad = kMasaSolar * 9.8510e-6;  // r_s/c = 42,4 s
inline constexpr double kParametroCritico = 2.598076211353316;        // 3*sqrt(3)/2
inline constexpr double kDiscoInterior = 3.0;
inline constexpr double kDiscoExterior = 12.0;

// Caída libre desde el reposo en el infinito.
inline double velocidad(double r) { return std::sqrt(1.0 / r); }
inline double tiempoHastaSingularidad(double r) { return 2.0 / 3.0 * r * std::sqrt(r); }
inline double radioConTiempo(double restante) { return std::cbrt(2.25 * restante * restante); }

// Radio angular de la sombra para quien cae, en radianes desde el centro del agujero.
// El rayo crítico cumple r*s = b_c*(1 + beta*c). Vale también dentro del horizonte.
inline double sombraEnCaida(double r) {
    const double b = kParametroCritico, beta = velocidad(r);
    const double a = b * b * beta * beta + r * r;
    const double raiz = std::sqrt(std::max(0.0, b * b * beta * beta * b * b - a * (b * b - r * r)));
    return std::acos(-(-b * b * beta + (r > 1.5 ? -raiz : raiz)) / a);
}

// Observador del modo cinematográfico: 1 = quieto (r >= 5), 0 = en caída (r <= 1). Quieto no
// se puede llegar al horizonte: la sombra taparía todo el cielo. Con este tramo intermedio la
// sombra crece siempre, sin encoger ni saltar.
inline double quietud(double r) {
    const double t = std::clamp((r - 1.0) / 4.0, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

// Radio angular de la sombra para un observador entre la caída (parte = 0) y la quietud
// (parte = 1, solo fuera): la de quien cae, con la aberración de alejarse a parte * beta.
inline double sombraObservador(double r, double parte) {
    const double w = parte * velocidad(r), c = -std::cos(sombraEnCaida(r));
    return std::acos(std::clamp(-(c + w) / (1.0 + w * c), -1.0, 1.0));
}

inline double sombraCine(double r) { return sombraObservador(r, quietud(r)); }

}  // namespace fisica

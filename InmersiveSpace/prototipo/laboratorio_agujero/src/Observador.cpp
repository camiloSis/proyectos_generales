#include "Observador.h"

#include <algorithm>
#include <limits>

namespace {

double primitiva(double w) {
    const double q = 1.0 + std::exp(w);
    return q * q * q / 3.0 + q * q / 2.0 + q + w;
}

double wDe(double veces) { return std::log(std::sqrt(veces) - 1.0); }

}  // namespace

void Observador::reiniciar(const fisica::Agujero& agujero, double umbral) {
    vista_.reiniciar(agujero, umbral);
    reloj_ = 0.0;
    w_ = wDe(vista_.inicio() / agujero.radio());
    fase_ = primitiva(w_);
    altura_ = vista_.inicio() / agujero.radio() - 1.0;
}

void Observador::avanzar(double dt) {
    reloj_ += dt;
    const fisica::Agujero& a = vista_.agujero();
    const double meta = fase_ - reloj_ * fisica::kLuz / (2.0 * a.radio());
    // La primitiva crece y es convexa en w: Newton converge siempre, y empieza cerca.
    for (int i = 0; i < 60; ++i) {
        const double q = 1.0 + std::exp(w_);
        const double cambio = (primitiva(w_) - meta) / (q * q * q);
        w_ -= cambio;
        if (std::fabs(cambio) < 1e-13 * std::max(std::fabs(w_), 1.0)) break;
    }
    const double e = std::exp(w_);
    altura_ = e * (2.0 + e);
    vista_.avanzar(std::max(vista_.restante() - fisica::tiempoRestante(a, a.radio() * (1.0 + altura_)), 0.0));
}

double Observador::g() const {
    const double e = std::exp(w_);
    return e / (1.0 + e);
}

double Observador::brillo() const {
    const double g2 = g() * g();
    return g2 * g2;
}

double Observador::escalaDeTiempo() const {
    return vista_.restante() + 2.0 * vista_.agujero().radio() / fisica::kLuz;
}

double Observador::llegada(double r) const {
    const fisica::Agujero& a = vista_.agujero();
    if (r <= a.radio()) return std::numeric_limits<double>::infinity();
    return (fase_ - primitiva(wDe(r / a.radio()))) * 2.0 * a.radio() / fisica::kLuz;
}

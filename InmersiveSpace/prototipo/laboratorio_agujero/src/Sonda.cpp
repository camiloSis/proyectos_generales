#include "Sonda.h"

#include <algorithm>

namespace {

// x'' = k(T) x, con T el tiempo que falta. RK4.
template <typename Coeficiente>
void integrar(double& x, double& v, double h, Coeficiente k) {
    const double a = k(0.0), b = k(0.5 * h), c = k(h);
    const double x1 = v, v1 = a * x;
    const double x2 = v + 0.5 * h * v1, v2 = b * (x + 0.5 * h * x1);
    const double x3 = v + 0.5 * h * v2, v3 = b * (x + 0.5 * h * x2);
    const double x4 = v + h * v3, v4 = c * (x + h * x3);
    x += h / 6.0 * (x1 + 2.0 * x2 + 2.0 * x3 + x4);
    v += h / 6.0 * (v1 + 2.0 * v2 + 2.0 * v3 + v4);
}

}  // namespace

void Sonda::reiniciar(const fisica::Agujero& agujero, double umbral) {
    agujero_ = agujero;
    umbral_ = umbral;
    // Se la empieza a mirar antes de la rotura, y siempre fuera del agujero.
    inicio_ = std::max(3.0 * roturaPrevista(), 6.0 * agujero_.radio());
    restante_ = fisica::tiempoRestante(agujero_, inicio_);
    reloj_ = rotura_ = 0.0;
    trozos_.assign(1, Trozo{});
}

double Sonda::marea(double longitud) const {
    return fisica::mareaRadial(agujero_, r()) * longitud / fisica::kGravedad;
}

void Sonda::partir() {
    for (std::size_t i = 0; i < trozos_.size();) {
        const Trozo entero = trozos_[i];
        if (entero.cantidad == 1 || marea(entero.longitud()) <= umbral_) {
            ++i;
            continue;
        }
        if (rotura_ <= 0.0) rotura_ = r();
        // Las mitades salen con la misma velocidad: hasta ahora iban unidas.
        Trozo mitad = entero;
        mitad.cantidad = entero.cantidad / 2;
        const double lado = 0.5 * mitad.longitud();
        mitad.x = entero.x - lado;
        trozos_[i] = mitad;
        mitad.primero += mitad.cantidad;
        mitad.x = entero.x + lado;
        trozos_.insert(trozos_.begin() + static_cast<std::ptrdiff_t>(i) + 1, mitad);
        // Sin avanzar: cada mitad se vuelve a revisar.
    }
}

void Sonda::paso(double h) {
    const auto radial = [&](double t) { return fisica::mareaRadial(agujero_, fisica::distancia(agujero_, restante_ - t)); };
    const auto lateral = [&](double t) { return fisica::mareaLateral(agujero_, fisica::distancia(agujero_, restante_ - t)); };
    for (Trozo& t : trozos_) {
        integrar(t.x, t.v, h, radial);
        if (t.cantidad > 1) continue;
        integrar(t.largo, t.vLargo, h, radial);
        integrar(t.ancho, t.vAncho, h, lateral);
    }
    restante_ -= h;
    reloj_ += h;
    partir();
}

void Sonda::avanzar(double dtau) {
    const double fin = fisica::tiempoRestante(agujero_, kFinal * agujero_.radio());
    double falta = std::min(dtau, restante_ - fin);
    while (falta > 0.0) {
        const double h = std::min(falta, 0.005 * restante_);
        paso(h);
        falta -= h;
    }
}

double Sonda::extension() const {
    const auto medio = [](const Trozo& t) { return 0.5 * t.longitud() * t.largo; };
    return trozos_.back().x + medio(trozos_.back()) - trozos_.front().x + medio(trozos_.front());
}

Estado Sonda::estado() const {
    if (r() < agujero_.radio()) return Estado::Dentro;
    if (rotura_ > 0.0) return Estado::Rota;
    return marea() > 0.1 * umbral_ ? Estado::Estirandose : Estado::Entera;
}

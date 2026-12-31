#include "Camara.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {

constexpr float kGrado = std::numbers::pi_v<float> / 180.0f;
constexpr float kMasLejos = 500.0f;
// Sin llegar a la vertical: ahí "derecha" dejaría de estar definida.
constexpr float kTopeCabeceo = 89 * kGrado;

// Dentro del horizonte el trazado no vale. Sin horizonte se evita el interior del anillo, donde
// tampoco hay un observador válido si la carga es grande.
float radioMinimo(const Parametros& p) { return std::max(1.1f * radioHorizonte(p.giro, p.carga), 0.5f); }

float radioKerr(Vec3 x, float giro) {
    float a2 = giro * giro;
    float rho2 = x.x * x.x + x.y * x.y + x.z * x.z - a2;
    return std::sqrt(std::max(0.5f * (rho2 + std::sqrt(rho2 * rho2 + 4 * a2 * x.z * x.z)), 0.0f));
}

}  // namespace

float radioHorizonte(float giro, float carga) {
    float d = 1 - giro * giro - carga * carga;
    return d < 0 ? 0 : 1 + std::sqrt(d);
}

void Camara::colocar(const Parametros& p) {
    float altura = p.altura * kGrado, vuelta = p.vuelta * kGrado;
    posicion_ = p.distancia * Vec3{std::cos(altura) * std::cos(vuelta), std::cos(altura) * std::sin(vuelta), std::sin(altura)};
    rumbo_ = vuelta + std::numbers::pi_v<float> - p.desvio * kGrado;
    cabeceo_ = std::clamp(-altura + p.cabeceo * kGrado, -kTopeCabeceo, kTopeCabeceo);
    alejarDelHorizonte(p);
}

void Camara::anotar(Parametros& p) const {
    float vuelta = std::atan2(posicion_.y, posicion_.x);
    float altura = std::atan2(posicion_.z, std::hypot(posicion_.x, posicion_.y));
    p.distancia = std::clamp(distancia(), 0.5f, kMasLejos);
    p.vuelta = vuelta / kGrado;
    p.altura = altura / kGrado;
    // remainder deja el ángulo entre -180 y 180.
    p.desvio = std::remainder((vuelta - rumbo_) / kGrado + 180, 360.0f);
    p.cabeceo = (cabeceo_ + altura) / kGrado;
}

void Camara::girar(float derecha, float arriba) {
    rumbo_ -= derecha;
    cabeceo_ = std::clamp(cabeceo_ + arriba, -kTopeCabeceo, kTopeCabeceo);
}

void Camara::mover(float adelante, float haciaDerecha, float haciaArriba, float segundos, const Parametros& p) {
    if (adelante == 0 && haciaDerecha == 0 && haciaArriba == 0) return;
    float libre = std::max(radio(p.giro) - radioHorizonte(p.giro, p.carga), 0.2f);
    float paso = velocidad_ * libre * segundos;
    posicion_ = posicion_ + paso * (adelante * frente() + haciaDerecha * derecha() + haciaArriba * arriba());
    if (distancia() > kMasLejos) posicion_ = kMasLejos / distancia() * posicion_;
    alejarDelHorizonte(p);
}

void Camara::cambiarVelocidad(float muescas) {
    velocidad_ = std::clamp(velocidad_ * std::pow(1.2f, muescas), 0.02f, 5.0f);
}

void Camara::alejarDelHorizonte(const Parametros& p) {
    float minimo = radioMinimo(p);
    if (radio(p.giro) >= minimo) return;
    if (distancia() < 1e-3f) posicion_ = {0, -1e-3f, 0};
    // Se empuja hacia fuera, en línea recta desde el centro, hasta la superficie r = mínimo. Así, al
    // chocar en diagonal, la cámara resbala en vez de quedarse pegada.
    Vec3 dentro = posicion_;
    float cerca = 1, lejos = 2;
    auto radioCon = [&](float k) { return radioKerr(k * dentro, p.giro); };
    while (radioCon(lejos) < minimo) lejos *= 2;
    for (int i = 0; i < 30; i++) {
        float medio = 0.5f * (cerca + lejos);
        (radioCon(medio) < minimo ? cerca : lejos) = medio;
    }
    posicion_ = lejos * dentro;
}

Vec3 Camara::frente() const {
    return {std::cos(cabeceo_) * std::cos(rumbo_), std::cos(cabeceo_) * std::sin(rumbo_), std::sin(cabeceo_)};
}
Vec3 Camara::derecha() const { return {std::sin(rumbo_), -std::cos(rumbo_), 0}; }
Vec3 Camara::arriba() const {
    return {-std::sin(cabeceo_) * std::cos(rumbo_), -std::sin(cabeceo_) * std::sin(rumbo_), std::cos(cabeceo_)};
}
float Camara::distancia() const { return std::hypot(posicion_.x, posicion_.y, posicion_.z); }
float Camara::radio(float giro) const { return radioKerr(posicion_, giro); }

#include "VistaABordo.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"

Vector3 VistaABordo::origen() {
    return {0.0f, std::sin(40.0f * DEG2RAD), std::cos(40.0f * DEG2RAD)};
}

Mirada VistaABordo::mirada(Vector3 afuera, float r, bool atras) {
    Mirada m;
    m.posicion = Vector3Scale(afuera, r);
    m.frente = atras ? afuera : Vector3Negate(afuera);
    m.derecha = Vector3Normalize(Vector3CrossProduct(m.frente, {0.0f, 1.0f, 0.0f}));
    m.arriba = Vector3CrossProduct(m.derecha, m.frente);
    return m;
}

void VistaABordo::preparar(const Trazador& trazador, const Sonda& sonda, Ajustes ajustes, Rectangle zona) {
    const int ancho = static_cast<int>(zona.width / 2.0f) - 1, alto = static_cast<int>(zona.height);
    const float r = static_cast<float>(sonda.r() / sonda.agujero().radio());
    // Sin lente no hay manera de describir el interior: vuelve poco a poco antes de cruzar.
    ajustes.lente = std::max(ajustes.lente, 1.0f - suave(1.05f, 1.8f, r));
    for (int i = 0; i < 2; ++i) {
        Mirada m = mirada(origen(), r, i == 1);
        // 90 grados en el lado más corto.
        m.campoVertical = 2.0f * RAD2DEG * std::atan(std::max(1.0f, static_cast<float>(alto) / static_cast<float>(ancho)));
        tomas_[i].ajustar(ancho, alto);
        trazador.dibujar(m, ajustes, tomas_[i]);
    }
}

void VistaABordo::dibujar(const Interfaz& interfaz, const Sonda& sonda, const Ajustes& ajustes, Rectangle zona) const {
    const float mitad = std::floor(zona.width / 2.0f) + 1.0f, ancho = mitad - 32.0f;
    tomas_[0].pintar(zona.x, zona.y);
    tomas_[1].pintar(zona.x + mitad, zona.y);
    const double beta = fisica::beta(sonda.agujero(), sonda.r()), veces = sonda.r() / sonda.agujero().radio();
    DrawRectangleRec({zona.x, zona.y, zona.width, 34.0f}, Fade(BLACK, 0.55f));
    DrawRectangleRec({zona.x, zona.y + zona.height - 60.0f, zona.width, 60.0f}, Fade(BLACK, 0.55f));
    const float x[2]{zona.x + 16.0f, zona.x + mitad + 16.0f};
    interfaz.ajustado("A bordo, hacia el agujero", x[0], zona.y + 10.0f, 17.0f, ancho, espacio::kTexto);
    interfaz.ajustado("A bordo, hacia atrás", x[1], zona.y + 10.0f, 17.0f, ancho, espacio::kTexto);
    const bool sinLente = ajustes.lente < 0.5f && veces > 1.8;
    const double sombra = 2.0 * (sinLente ? fisica::bolaEnCaida(veces) : fisica::sombraEnCaida(veces)) * RAD2DEG;
    const float y = zona.y + zona.height - 30.0f;
    interfaz.ajustado((sinLente ? "El agujero ocupa " : "La sombra ocupa ") + cifra(sombra) + " grados", x[0], y, 16.0f, ancho, espacio::kTenue);
    interfaz.ajustado("Cielo justo detrás: g = 1/(1 + v/c) = " + cifra(1.0 / (1.0 + beta)), x[1], y, 16.0f, ancho, espacio::kAviso);
    if (sonda.rotura() > 0.0) interfaz.ajustado("La sonda se rompió; la cámara sigue cayendo", x[0], y - 24.0f, 16.0f, ancho, espacio::kPeligro);
    if (ajustes.lente < 0.5f && veces <= 1.8) interfaz.ajustado("Tan cerca la lente no se puede apagar", x[1], y - 24.0f, 16.0f, ancho, espacio::kHorizonte);
}

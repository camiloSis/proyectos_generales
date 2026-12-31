#include "VistaLateral.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"

namespace {

constexpr float kCede = 0.18f;  // alargamiento que se dibuja justo antes de romperse; el real no se vería

Color porTension(float t) {
    t = Clamp(t, 0.0f, 1.0f);
    return t < 0.5f ? ColorLerp(colores::kSonda, colores::kAviso, t * 2.0f) : ColorLerp(colores::kAviso, colores::kPeligro, t * 2.0f - 1.0f);
}

void flecha(Vector2 desde, Vector2 hasta, float grosor, Color color) {
    const Vector2 d = Vector2Subtract(hasta, desde);
    const float largo = Vector2Length(d);
    if (largo < 4.0f) return;
    const Vector2 u = Vector2Scale(d, 1.0f / largo), n{-u.y, u.x};
    const float punta = std::min(3.6f * grosor, largo);
    const Vector2 base = Vector2Subtract(hasta, Vector2Scale(u, punta));
    DrawLineEx(desde, base, grosor, color);
    DrawTriangle(hasta, Vector2Subtract(base, Vector2Scale(n, punta * 0.55f)), Vector2Add(base, Vector2Scale(n, punta * 0.55f)), color);
}

}  // namespace

void VistaLateral::reiniciar() {
    *this = VistaLateral{};
}

void VistaLateral::actualizar(const Sonda& sonda, float dt) {
    const double meta = std::max(1.8 * Sonda::kLongitud, 1.5 * sonda.extension());
    ancho_ += (meta - ancho_) * (1.0 - std::exp(-6.0 * static_cast<double>(dt)));
    // Tras romperse, recupera su forma poco a poco.
    const double cede = sonda.rotura() > 0.0 ? 0.0 : std::min(sonda.marea() / sonda.umbral(), 1.0);
    cesion_ += (cede - cesion_) * (1.0 - std::exp(-10.0 * static_cast<double>(dt)));
}

void VistaLateral::dibujar(const Interfaz& interfaz, const Sonda& sonda, Rectangle zona) const {
    const float camino = 168.0f;
    DrawRectangleRec(zona, colores::kFondo);
    dibujarSonda(interfaz, sonda, {zona.x, zona.y, zona.width, zona.height - camino});
    dibujarCamino(interfaz, sonda, {zona.x, zona.y + zona.height - camino, zona.width, camino});
}

void VistaLateral::dibujarSonda(const Interfaz& interfaz, const Sonda& sonda, Rectangle zona) const {
    const float escala = zona.width / static_cast<float>(ancho_);  // píxeles por metro
    const Vector2 centro{zona.x + zona.width / 2.0f, zona.y + zona.height * 0.50f};
    BeginScissorMode(static_cast<int>(zona.x), static_cast<int>(zona.y), static_cast<int>(zona.width), static_cast<int>(zona.height));
    for (int i = 0; i < 9; ++i) {  // el agujero está hacia allá
        const float y = zona.y + zona.height * (0.14f + 0.09f * static_cast<float>(i));
        DrawLineEx({zona.x, y}, {zona.x + zona.width, y + (centro.y - y) * 0.35f}, 1.0f, {216, 225, 240, 255});
    }

    const double porSegmento = Sonda::kLongitud / Sonda::kSegmentos;
    const float cesion = 1.0f + kCede * static_cast<float>(cesion_);
    for (const Sonda::Trozo& t : sonda.trozos()) {
        const double tirante = sonda.marea(t.longitud()) / sonda.umbral();
        for (int i = 0; i < t.cantidad; ++i) {
            const double lugar = (i + 0.5) / t.cantidad * 2.0 - 1.0;  // de -1 a 1 dentro del trozo
            const double x = (t.x + lugar * 0.5 * t.longitud()) * static_cast<double>(cesion);
            const float largo = std::max(static_cast<float>(porSegmento * t.largo) * cesion * escala, 1.5f);
            // La punta se afila; la cola es recta.
            const int indice = t.primero + i;
            const float punta = Clamp(static_cast<float>(Sonda::kSegmentos - indice) / 7.0f, 0.18f, 1.0f);
            const float estrecha = 1.0f - 0.5f * kCede * static_cast<float>(cesion_);
            const float alto = std::max(static_cast<float>(Sonda::kAncho * std::fabs(t.ancho)) * std::sqrt(punta) * estrecha * escala, 2.0f);
            // La tensión es máxima en el medio de cada trozo y nula en sus extremos.
            const float tension = static_cast<float>(tirante * (1.0 - lugar * lugar));
            const Color color = t.cantidad == 1 ? Color{240, 112, 70, 255} : porTension(tension);
            const Rectangle caja{centro.x + static_cast<float>(x) * escala - largo / 2.0f, centro.y - alto / 2.0f, largo, alto};
            DrawRectangleGradientV(static_cast<int>(caja.x), static_cast<int>(caja.y), std::max(static_cast<int>(std::ceil(caja.width)), 1), std::max(static_cast<int>(caja.height), 1),
                                   ColorBrightness(color, 0.25f), ColorBrightness(color, -0.25f));
            if (largo > 7.0f) DrawLineEx({caja.x, caja.y}, {caja.x, caja.y + alto}, 1.0f, {255, 255, 255, 120});
        }
    }
    dibujarMarea(interfaz, sonda, zona, escala);

    // Regla y tamaño original.
    const float metros = static_cast<float>(std::pow(10.0, std::floor(std::log10(ancho_ * 0.35))));
    const float regla = metros * escala, y = zona.y + zona.height - 34.0f;
    DrawLineEx({zona.x + 24.0f, y}, {zona.x + 24.0f + regla, y}, 2.0f, colores::kTexto);
    for (const float lado : {0.0f, regla}) DrawLineEx({zona.x + 24.0f + lado, y - 5.0f}, {zona.x + 24.0f + lado, y + 5.0f}, 2.0f, colores::kTexto);
    interfaz.texto(distanciaTexto(static_cast<double>(metros)), zona.x + 32.0f + regla, y - 10.0f, 17.0f, colores::kTexto);
    const float original = static_cast<float>(Sonda::kLongitud) * escala / 2.0f, base = centro.y + zona.height * 0.30f;
    DrawLineEx({centro.x - original, base}, {centro.x + original, base}, 2.0f, colores::kTenue);
    for (const float lado : {-original, original}) DrawLineEx({centro.x + lado, base - 5.0f}, {centro.x + lado, base + 5.0f}, 2.0f, colores::kTenue);
    interfaz.centrado("largo original: 2 m", centro.x, base + 7.0f, 16.0f, colores::kTenue);
    interfaz.derecha("Hacia el agujero  >", zona.x + zona.width - 20.0f, centro.y - zona.height * 0.36f, 17.0f, colores::kTenue);
    EndScissorMode();
}

void VistaLateral::dibujarMarea(const Interfaz& interfaz, const Sonda& sonda, Rectangle zona, float escala) const {
    // Crecen con la marea hasta el umbral; luego se quedan en su tamaño máximo.
    const float fuerza = static_cast<float>(std::min(sonda.marea() / sonda.umbral(), 1.0));
    const float tirar = std::min(110.0f, zona.width * 0.13f) * std::sqrt(fuerza), apretar = tirar * 0.5f;  // la lateral es la mitad
    const float cx = zona.x + zona.width / 2.0f, cy = zona.y + zona.height * 0.50f;
    const float medio = static_cast<float>(sonda.extension() / 2.0) * escala * (1.0f + kCede * static_cast<float>(cesion_));
    const float alto = static_cast<float>(Sonda::kAncho) * 0.5f * escala;
    for (const float lado : {-1.0f, 1.0f}) flecha({cx + lado * (medio + 10.0f), cy}, {cx + lado * (medio + 10.0f + tirar), cy}, 4.0f, colores::kPeligro);
    for (const float lado : {-1.0f, 1.0f}) {
        for (const float x : {-0.5f, 0.0f, 0.5f}) {
            const float borde = cy + lado * (alto + 8.0f);
            flecha({cx + x * medio, borde + lado * apretar}, {cx + x * medio, borde}, 3.0f, colores::kSonda);
        }
    }
    interfaz.ajustado("Flechas: marea. Rojo, estira (2GM·x/r³); azul, aprieta (GM·y/r³).", zona.x + 24.0f, zona.y + 14.0f, 16.0f, zona.width - 48.0f, colores::kTenue);
    interfaz.ajustado("Escala exagerada: la sonda está ampliada, y su deformación antes de romperse, también.", zona.x + 24.0f, zona.y + 36.0f, 16.0f, zona.width - 48.0f, colores::kAviso);
}

void VistaLateral::dibujarCamino(const Interfaz& interfaz, const Sonda& sonda, Rectangle zona) const {
    const double rs = sonda.agujero().radio(), lejos = sonda.inicio(), cerca = Sonda::kFinal * rs;
    const float izquierda = zona.x + 40.0f, derecha = zona.x + zona.width - 40.0f, y = zona.y + 84.0f;
    const auto en = [&](double r) {
        const double t = std::log(lejos / r) / std::log(lejos / cerca);
        return izquierda + (derecha - izquierda) * static_cast<float>(std::clamp(t, 0.0, 1.0));
    };
    DrawLineEx({zona.x, zona.y}, {zona.x + zona.width, zona.y}, 1.0f, colores::kLinea);
    interfaz.texto("Distancia al centro, en escala logarítmica", zona.x + 24.0f, zona.y + 8.0f, 16.0f, colores::kTenue);

    const float borde = en(rs);
    DrawRectangleRec({borde, y - 26.0f, derecha - borde + 16.0f, 52.0f}, {20, 24, 38, 255});
    DrawLineEx({izquierda, y}, {derecha, y}, 2.0f, colores::kEje);
    float ultimo = -1000.0f;
    for (int e = -1; e < 8; ++e) {
        const double veces = std::pow(10.0, e);
        if (veces * rs > lejos || veces * rs < cerca) continue;
        const float x = en(veces * rs);
        DrawLineEx({x, y - 6.0f}, {x, y + 6.0f}, 2.0f, colores::kEje);
        if (std::fabs(x - ultimo) > 50.0f && std::fabs(x - borde) > 100.0f) interfaz.centrado(cifra(veces, 1) + " r_s", x, y + 34.0f, 15.0f, colores::kTenue);
        ultimo = x;
    }
    DrawLineEx({borde, y - 30.0f}, {borde, y + 30.0f}, 3.0f, colores::kHorizonte);
    interfaz.centrado("Horizonte: " + distanciaTexto(rs), borde, y + 34.0f, 16.0f, colores::kHorizonte);

    const bool rota = sonda.rotura() > 0.0;
    const double donde = rota ? sonda.rotura() : sonda.roturaPrevista();
    if (donde > cerca) {
        const float x = en(donde);
        for (int i = 0; i < 6; ++i) DrawLineEx({x, y - 30.0f + 10.0f * static_cast<float>(i)}, {x, y - 24.0f + 10.0f * static_cast<float>(i)}, 3.0f, colores::kPeligro);
        const std::string t = (rota ? "Se rompió a " : "Se romperá a ") + distanciaTexto(donde);
        const float mitad = interfaz.ancho(t, 16.0f) / 2.0f;
        interfaz.centrado(t, Clamp(x, zona.x + mitad + 12.0f, zona.x + zona.width - mitad - 12.0f), y + 56.0f, 16.0f, colores::kPeligro);
    }
    const float x = en(sonda.r());
    DrawTriangle({x, y - 5.0f}, {x + 9.0f, y - 22.0f}, {x - 9.0f, y - 22.0f}, colores::kSonda);
    DrawCircleV({x, y}, 5.0f, colores::kSonda);
    const std::string aqui = distanciaTexto(sonda.r());
    interfaz.centrado(aqui, Clamp(x, zona.x + 60.0f, zona.x + zona.width - 60.0f), y - 46.0f, 17.0f, colores::kTexto);
}

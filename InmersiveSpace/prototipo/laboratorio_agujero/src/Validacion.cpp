#include "Validacion.h"

#include <cmath>
#include <cstdio>

#include "Observador.h"
#include "Sonda.h"

namespace {

int fallos = 0;

void comprobar(const char* que, double valor, double esperado, double tolerancia) {
    const double error = std::fabs(valor / esperado - 1.0);
    const bool bien = error <= tolerancia;
    fallos += bien ? 0 : 1;
    std::printf("%s  %-58s %.6g (esperado %.6g, error %.1e)\n", bien ? "bien " : "FALLO", que, valor, esperado, error);
}

void comprobar(const char* que, bool bien) {
    fallos += bien ? 0 : 1;
    std::printf("%s  %s\n", bien ? "bien " : "FALLO", que);
}

// Baja hasta esa distancia con pasos como los de la pantalla.
void bajar(Sonda& sonda, double r) {
    const double meta = fisica::tiempoRestante(sonda.agujero(), r);
    while (sonda.restante() > meta * (1.0 + 1e-12)) sonda.avanzar(std::fmin(sonda.restante() * 0.0064, sonda.restante() - meta));
}

// Radio angular de la zona negra, medido en el shader: una fila muy estrecha de píxeles alrededor
// de donde debería estar el borde.
double medirBorde(const Trazador& trazador, double r, double esperado, float lente) {
    constexpr int kAncho = 2048;
    const float a = static_cast<float>(esperado), tangente = std::tan(1.5f * DEG2RAD);
    Mirada m;
    m.posicion = {0.0f, 0.0f, static_cast<float>(r)};
    m.frente = {std::sin(a), 0.0f, -std::cos(a)};
    m.derecha = {std::cos(a), 0.0f, std::sin(a)};
    m.campoVertical = 2.0f * std::atan(tangente / static_cast<float>(kAncho)) * RAD2DEG;
    const RenderTexture2D destino = cargarDestino(kAncho, 1, PIXELFORMAT_UNCOMPRESSED_R32G32B32A32);
    trazador.direcciones(m, {lente, false, 0.0f}, destino);
    const Image imagen = LoadImageFromTexture(destino.texture);
    const float* datos = static_cast<const float*>(imagen.data);
    int borde = 0;
    while (borde < kAncho && datos[borde * 4 + 3] < 0.5f) ++borde;
    UnloadImage(imagen);
    UnloadRenderTexture(destino);
    return esperado + std::atan((2.0 * borde / kAncho - 1.0) * static_cast<double>(tangente));
}

void validarLente(const Trazador& trazador) {
    for (const double r : {100.0, 20.0, 3.0, 1.0, 0.3, 0.05}) {
        const double a = fisica::sombraEnCaida(r);
        comprobar(TextFormat("lente: radio de la sombra a %g r_s, en grados", r), medirBorde(trazador, r, a, 1.0f) * RAD2DEG, a * RAD2DEG, 0.005);
    }
    for (const double r : {20.0, 3.0, 1.8}) {
        const double a = fisica::bolaEnCaida(r);
        comprobar(TextFormat("sin lente: radio de la bola a %g r_s, en grados", r), medirBorde(trazador, r, a, 0.0f) * RAD2DEG, a * RAD2DEG, 0.005);
    }
    // Sin lente queda la aberración: lo que se ve a 90 grados está en realidad hacia afuera.
    const double r = 4.0;
    Mirada m;
    m.posicion = {0.0f, 0.0f, static_cast<float>(r)};
    m.frente = {1.0f, 0.0f, 0.0f};
    m.derecha = {0.0f, 0.0f, 1.0f};
    m.campoVertical = 0.01f;
    const RenderTexture2D destino = cargarDestino(1, 1, PIXELFORMAT_UNCOMPRESSED_R32G32B32A32);
    trazador.direcciones(m, {0.0f, false, 0.0f}, destino);
    const Image imagen = LoadImageFromTexture(destino.texture);
    comprobar("aberración: coseno real de lo visto a 90 grados (beta)", static_cast<double>(static_cast<const float*>(imagen.data)[2]), std::sqrt(1.0 / r), 1e-3);
    UnloadImage(imagen);
    UnloadRenderTexture(destino);
}

}  // namespace

int validar(const Trazador& trazador) {
    fallos = 0;
    Sonda sonda;
    sonda.reiniciar({10.0}, 10.0);
    comprobar("r_s con 10 soles, en km", sonda.agujero().radio() / 1000.0, 29.53, 1e-3);

    // dr/dtau = -c sqrt(r_s / r), integrada aparte con RK4 en pasos pequeños.
    {
        const fisica::Agujero a = sonda.agujero();
        double r = sonda.inicio(), tau = 0.0;
        while (r > 2.0 * a.radio()) {
            const auto f = [&](double q) { return -fisica::kLuz * std::sqrt(a.radio() / q); };
            const double h = 1e-4 * r / fisica::kLuz;
            const double k1 = f(r), k2 = f(r + 0.5 * h * k1), k3 = f(r + 0.5 * h * k2), k4 = f(r + h * k3);
            r += h / 6.0 * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
            tau += h;
        }
        sonda.avanzar(tau);
        comprobar("caída: r tras el mismo tiempo propio, en km", sonda.r() / 1000.0, r / 1000.0, 1e-7);
    }

    sonda.reiniciar({10.0}, 10.0);
    bajar(sonda, 2.0e6);
    comprobar("10 soles y 10 g: radio de rotura, en km", sonda.rotura() / 1000.0, 3800.0, 0.02);
    comprobar("  frente a la fórmula (2GM L / a)^(1/3)", sonda.rotura(), sonda.roturaPrevista(), 0.01);

    // Desviación geodésica: con T el tiempo que falta, x = A T^(4/3) + B T^(-1/3) e y = C T^(1/3) + D T^(2/3).
    // Umbral tan bajo que se deshace al empezar: todos los segmentos quedan libres desde ahí.
    {
        sonda.reiniciar({10.0}, 10.0);
        sonda.ponerUmbral(1e-9);
        const double t0 = sonda.restante();
        sonda.avanzar(t0 * 1e-9);  // aquí se parte
        const double x0 = sonda.trozos().back().x;
        bajar(sonda, 1.0 * sonda.agujero().radio());
        const double q = sonda.restante() / t0;
        const double largo = 0.2 * std::pow(q, 4.0 / 3.0) + 0.8 * std::pow(q, -1.0 / 3.0);
        const double ancho = 2.0 * std::pow(q, 1.0 / 3.0) - std::pow(q, 2.0 / 3.0);
        comprobar("marea a lo largo: separación en el horizonte, en m", sonda.trozos().back().x, x0 * largo, 1e-5);
        comprobar("marea a los lados: ancho en el horizonte", sonda.trozos().back().ancho, ancho, 1e-5);
        comprobar("  se deshace en todos los segmentos", sonda.trozos().size() == Sonda::kSegmentos);
    }

    sonda.reiniciar({4.3e6}, 10.0);
    bajar(sonda, 0.999 * sonda.agujero().radio());
    comprobar("4,3 millones: dentro del horizonte", sonda.estado() == Estado::Dentro);
    comprobar("4,3 millones: lo cruza entera", sonda.trozos().size() == 1 && sonda.rotura() <= 0.0);
    std::printf("       marea al cruzar: %.2e g; se rompería a %.4f r_s\n", sonda.marea(), sonda.roturaPrevista() / sonda.agujero().radio());

    // Observador lejano: dt = dtau / (1 - beta), sumado aparte con pasos pequeños.
    {
        Observador lejano;
        lejano.reiniciar({10.0}, 10.0);
        const fisica::Agujero a = lejano.vista().agujero();
        const double meta = 1.001 * a.radio(), total = fisica::tiempoRestante(a, lejano.vista().inicio());
        double falta = total, t = 0.0;
        const double fin = fisica::tiempoRestante(a, meta), borde = fisica::tiempoRestante(a, a.radio());
        while (falta > fin) {
            const double h = std::fmin(1e-4 * (falta - borde), falta - fin);
            t += h / (1.0 - fisica::beta(a, fisica::distancia(a, falta - 0.5 * h)));
            falta -= h;
        }
        comprobar("observador: hora a la que la ve a 1,001 r_s, en ms", lejano.llegada(meta) * 1e3, t * 1e3, 1e-7);
        for (int i = 0; i < 1000; ++i) lejano.avanzar(t / 1000.0);
        comprobar("  y a esa hora la ve ahí, en r_s", 1.0 + lejano.altura(), 1.001, 1e-7);
        comprobar("  g = 1 - beta", lejano.g(), 1.0 - fisica::beta(a, meta), 1e-6);
        comprobar("  reloj de la sonda que ve, en ms", lejano.vista().reloj() * 1e3, (total - falta) * 1e3, 1e-9);
        comprobar("  la ve rota donde se rompió, en km", lejano.vista().rotura() / 1000.0, 3783.0, 0.01);
        // Al final g cae como exp(-c t / 2 r_s), y nunca llega a cero.
        const double g0 = lejano.g(), plazo = 2.0 * a.radio() / fisica::kLuz;
        lejano.avanzar(20.0 * plazo);
        comprobar("  se apaga: ln(g) tras 20 veces 2 r_s / c", std::log(lejano.g() / g0), -20.0, 1e-3);
        lejano.avanzar(500.0 * plazo);
        comprobar("  nunca se la ve cruzar", lejano.altura() > 0.0 && lejano.g() > 0.0 && lejano.vista().estado() != Estado::Dentro);
        comprobar("  la luz del horizonte no llega", std::isinf(lejano.llegada(a.radio())));
    }

    validarLente(trazador);

    sonda.avanzar(1e9);
    comprobar("se detiene antes de la singularidad", sonda.terminada() && std::isfinite(sonda.extension()));
    std::printf(fallos == 0 ? "\nTodo bien\n" : "\n%d fallos\n", fallos);
    return fallos;
}

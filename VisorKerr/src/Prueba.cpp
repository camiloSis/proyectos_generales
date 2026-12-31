#include "Prueba.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <iostream>
#include <vector>

#include "Imagen.h"
#include "Shader.h"
#include "Trazador.h"

namespace {

constexpr int kRayos = 4001;
struct Rayo {
    float b, estado, h, pasos;
};
struct Caso {
    float giro, carga;
    double menos, mas;  // bordes teóricos de la sombra
};

Caso conGiro(double a) {
    return {static_cast<float>(a), 0, -(6 * std::cos(std::acos(a) / 3) + a), 6 * std::cos(std::acos(-a) / 3) - a};
}

// Sin giro también hay fórmula: la luz da vueltas en r, y de ahí sale b.
Caso conCarga(double q) {
    double r = (3 + std::sqrt(9 - 8 * q * q)) / 2, b = r * r / std::sqrt(r * r - 2 * r + q * q);
    return {0, static_cast<float>(q), -b, b};
}

}  // namespace

int probarSombra(const std::filesystem::path& raiz, float calidad) {
    int fallos = 0;
    auto ver = [&](bool bien, const std::string& texto) {
        fallos += !bien;
        std::cout << (bien ? "  bien  " : "  FALLO ") << texto << '\n';
    };

    Shader shader(raiz / "pruebas/sombra.frag");
    Lienzo lienzo(GL_RGBA32F);
    lienzo.ajustar(kRayos, 1);
    std::vector<Rayo> rayos(kRayos);
    std::cout << "Sombra con el shader real, calidad " << calidad << '\n';

    for (const Caso& caso : {conGiro(0), conGiro(0.6), conGiro(0.9), conCarga(0.7)}) {
        std::cout << std::format("a = {}, Q = {}\n", caso.giro, caso.carga);
        glBindFramebuffer(GL_FRAMEBUFFER, lienzo.id());
        shader.usar();
        shader.poner("giro", caso.giro);
        shader.poner("carga", caso.carga);
        shader.poner("calidad", calidad);
        shader.poner("pasos", 700.0f);
        shader.poner("rayos", static_cast<float>(kRayos));
        dibujarPorFranjas(kRayos, 1);
        glReadPixels(0, 0, kRayos, 1, GL_RGBA, GL_FLOAT, rayos.data());

        // Los estados son los de kerr.glsl: 0 capturado, 1 escapa, 2 sin pasos.
        double menos = 1e9, mas = -1e9, ancho = 0, h = 0;
        int sinPasos = 0;
        for (int i = 0; i < kRayos; i++) {
            const Rayo& r = rayos[i];
            if (i > 0) ancho = std::max(ancho, std::abs(static_cast<double>(r.b) - rayos[i - 1].b));
            if (r.estado == 0) {
                menos = std::min<double>(menos, r.b);
                mas = std::max<double>(mas, r.b);
            } else if (r.estado == 1) {
                // Escrito así para que un nan cuente como error.
                if (!(std::abs(r.h) <= h)) h = std::isnan(r.h) ? 1e9 : std::abs(r.h);
            } else {
                sinPasos++;
            }
        }
        auto borde = [&](const char* nombre, double medido, double teoria) {
            ver(std::abs(medido - teoria) <= 0.005 * std::abs(teoria) + ancho,
                std::format("{} = {:.4f}, teoría {:.4f}, error {:.3f} %", nombre, medido, teoria, 100 * std::abs(medido / teoria - 1)));
        };
        borde("b-", menos, caso.menos);
        borde("b+", mas, caso.mas);
        ver(h < 1e-3, std::format("H al escapar: máximo {:.1e}", h));
        ver(sinPasos <= 2, std::format("rayos sin pasos: {}", sinPasos));
    }
    std::cout << (fallos ? std::format("{} fallos\n", fallos) : "Todo bien\n");
    return fallos;
}

#include "Recorrido.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <fstream>
#include <stdexcept>

namespace {

// Pendiente en un punto intermedio, dadas las de los tramos vecinos y lo que duran (Fritsch y Butland).
// Si la curva cambia de sentido vale 0. Así nunca se pasa de los valores de los puntos: con otras
// curvas suaves, una cámara que se acerca y se aleja podría acabar dentro del agujero.
float pendiente(float antes, float despues, float duraAntes, float duraDespues) {
    if (antes * despues <= 0) return 0;
    float a = 2 * duraDespues + duraAntes, b = duraDespues + 2 * duraAntes;
    return (a + b) / (a / antes + b / despues);
}

// valor(i): el del punto i. tramo: el que contiene al instante.
template <typename Valor>
float interpolar(const std::vector<Recorrido::Punto>& puntos, size_t tramo, float segundo, Valor valor) {
    auto dura = [&](size_t i) { return puntos[i + 1].segundo - puntos[i].segundo; };
    auto inclina = [&](size_t i) { return (valor(i + 1) - valor(i)) / dura(i); };
    float aqui = inclina(tramo), h = dura(tramo), u = (segundo - puntos[tramo].segundo) / h;
    float m0 = tramo > 0 ? pendiente(inclina(tramo - 1), aqui, dura(tramo - 1), h) : aqui;
    float m1 = tramo + 2 < puntos.size() ? pendiente(aqui, inclina(tramo + 1), h, dura(tramo + 1)) : aqui;
    // Cúbica de Hermite: pasa por los dos puntos con esas pendientes.
    float v = 1 - u;
    return v * v * (1 + 2 * u) * valor(tramo) + u * u * (3 - 2 * u) * valor(tramo + 1) + h * u * v * (v * m0 - u * m1);
}

}  // namespace

Parametros Recorrido::en(float segundo) const {
    if (puntos.size() == 1 || segundo <= puntos.front().segundo) return puntos.front().parametros;
    if (segundo >= puntos.back().segundo) return puntos.back().parametros;
    size_t tramo = 0;
    while (puntos[tramo + 1].segundo <= segundo) tramo++;

    Parametros p = puntos[tramo].parametros;  // los de Mezcla::Escalon quedan así
    for (const Ajuste& a : ajustes()) {
        auto crudo = [&](size_t i) { return puntos[i].parametros.*a.valor; };
        float valor = 0;
        if (a.mezcla == Mezcla::Escalon) continue;
        if (a.mezcla == Mezcla::Continua) valor = interpolar(puntos, tramo, segundo, crudo);
        if (a.mezcla == Mezcla::Proporcional)
            valor = std::exp(interpolar(puntos, tramo, segundo, [&](size_t i) { return std::log(crudo(i)); }));
        if (a.mezcla == Mezcla::Angulo) {
            // De un punto al siguiente se gira por el lado corto: de 170 a -170 hay 20 grados, no 340.
            auto seguido = [&](size_t hasta) {
                float angulo = crudo(0);
                for (size_t i = 1; i <= hasta; i++) angulo += std::remainder(crudo(i) - crudo(i - 1), 360.0f);
                return angulo;
            };
            valor = std::remainder(interpolar(puntos, tramo, segundo, seguido), 360.0f);
        }
        p.*a.valor = std::clamp(valor, a.minimo, a.maximo);
    }
    return p;
}

void guardarRecorrido(const Recorrido& recorrido, const std::filesystem::path& archivo) {
    std::ofstream salida(archivo);
    salida << "# Recorrido de Visor de Kerr\n";
    for (size_t i = 0; i < recorrido.puntos.size(); i++) {
        const Recorrido::Punto& punto = recorrido.puntos[i];
        salida << std::format("\npunto={}\n", punto.segundo);
        for (const Ajuste& a : ajustes()) {
            float valor = punto.parametros.*a.valor;
            if (i == 0 || valor != recorrido.puntos[i - 1].parametros.*a.valor) salida << std::format("{}={}\n", a.nombre, valor);
        }
    }
    salida.close();
    if (!salida) throw std::runtime_error("no se pudo escribir " + archivo.string());
}

Recorrido cargarRecorrido(const std::filesystem::path& archivo) {
    Recorrido recorrido;
    auto& puntos = recorrido.puntos;
    leerClaves(archivo, [&](const std::string& clave, const std::string& texto) {
        if (clave != "punto") {
            if (puntos.empty()) throw std::runtime_error("antes debe haber una línea punto=SEGUNDOS");
            poner(puntos.back().parametros, clave, texto);
            return;
        }
        float segundo = leerNumero(clave, texto);
        if (puntos.empty() ? segundo != 0 : !(segundo > puntos.back().segundo && segundo <= 3600))
            throw std::runtime_error("el primer punto va en 0 y los demás en orden, hasta 3600");
        puntos.push_back({segundo, puntos.empty() ? Parametros() : puntos.back().parametros});
    });
    if (puntos.empty()) throw std::runtime_error(archivo.string() + ": no tiene ningún punto");
    return recorrido;
}

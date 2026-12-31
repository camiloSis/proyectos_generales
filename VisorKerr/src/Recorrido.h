#pragma once
#include <filesystem>
#include <vector>

#include "Parametros.h"

// Recorrido de cámara: qué parámetros debe haber en ciertos instantes. Entre ellos se pasa con una
// curva suave, y no solo la cámara: también el giro, el disco o cualquier otro valor.
struct Recorrido {
    struct Punto {
        float segundo = 0;
        Parametros parametros;
    };
    std::vector<Punto> puntos;  // en orden de tiempo

    float duracion() const { return puntos.empty() ? 0 : puntos.back().segundo; }
    // Los parámetros en un instante. Requiere al menos un punto.
    Parametros en(float segundo) const;
};

// Archivo como el de los parámetros. Cada línea punto=SEGUNDOS empieza uno nuevo, que parte de los
// valores del anterior: basta con escribir lo que cambia.
void guardarRecorrido(const Recorrido& recorrido, const std::filesystem::path& archivo);
Recorrido cargarRecorrido(const std::filesystem::path& archivo);

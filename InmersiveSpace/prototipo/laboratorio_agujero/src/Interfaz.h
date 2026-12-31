#pragma once

#include <string>

#include "raylib.h"

// Tema claro: menú, panel, vista lateral y gráfica.
namespace colores {
inline constexpr Color kFondo{238, 243, 251, 255}, kPanel{255, 255, 255, 255}, kTexto{26, 34, 54, 255}, kTenue{88, 100, 126, 255};
inline constexpr Color kSonda{28, 108, 224, 255}, kAviso{170, 96, 0, 255}, kPeligro{208, 48, 40, 255}, kHorizonte{0, 134, 104, 255};
inline constexpr Color kLinea{206, 216, 232, 255}, kEje{140, 154, 180, 255}, kResalte{224, 236, 255, 255};
}  // namespace colores

// Sobre las imágenes del espacio, que son oscuras.
namespace espacio {
inline constexpr Color kTexto{240, 244, 252, 255}, kTenue{190, 200, 220, 255}, kSonda{140, 195, 255, 255};
inline constexpr Color kAviso{255, 200, 100, 255}, kPeligro{255, 120, 100, 255}, kHorizonte{120, 255, 210, 255};
}  // namespace espacio

// Texto y controles en pantalla.
class Interfaz {
public:
    Interfaz();
    ~Interfaz();
    Interfaz(const Interfaz&) = delete;
    Interfaz& operator=(const Interfaz&) = delete;

    void texto(const std::string& t, float x, float y, float tamano, Color color) const;
    // Reduce la letra si no cabe.
    void ajustado(const std::string& t, float x, float y, float tamano, float maximo, Color color) const;
    void centrado(const std::string& t, float x, float y, float tamano, Color color) const;
    void derecha(const std::string& t, float x, float y, float tamano, Color color) const;
    float ancho(const std::string& t, float tamano) const;

    // Los tres devuelven verdadero al pulsarlos.
    bool boton(const std::string& t, Rectangle zona, bool destacado, float tamano = 16.0f) const;
    bool tarjeta(Rectangle zona, bool elegida) const;
    bool interruptor(const std::string& t, Rectangle zona, bool encendido) const;

    // Control deslizante logarítmico. Devuelve verdadero si lo movieron.
    bool deslizante(const char* nombre, const std::string& valor, Rectangle zona, double& magnitud, double minimo, double maximo);

private:
    Font fuente_{};
    const char* agarrado_ = nullptr;
};

// Cifras legibles, con coma decimal.
std::string cifra(double valor, int significativas = 3);
// Con su unidad: "12 km", pero "12 millones de km".
std::string cantidad(double valor, const char* unidad, int significativas = 3);
std::string tiempoTexto(double segundos);
std::string distanciaTexto(double metros);

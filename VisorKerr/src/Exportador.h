#pragma once
#include <deque>
#include <filesystem>
#include <future>
#include <string>
#include <vector>

#include "Camara.h"
#include "Imagen.h"
#include "Recorrido.h"
#include "Trazador.h"

// Dibuja imágenes de cualquier tamaño y videos, a ratos: entre llamada y llamada a avanzar() la ventana
// puede seguir respondiendo. Hace un trabajo a la vez.
class Exportador {
public:
    explicit Exportador(Trazador& trazador) : trazador_(trazador) {}

    // Lanzan std::runtime_error si no se puede empezar.
    void imagen(const Parametros& parametros, const Camara& camara, int ancho, int alto, const std::filesystem::path& archivo);
    // Guarda los cuadros numerados en una carpeta junto al video y luego los une con ffmpeg.
    void video(const Recorrido& recorrido, int ancho, int alto, int fps, const std::filesystem::path& archivo);

    bool activo() const { return activo_; }
    // Trabaja más o menos ese tiempo. Devuelve true cuando termina. Si algo falla lanza el error y
    // abandona el trabajo.
    bool avanzar(double segundos);
    void cancelar();  // los cuadros ya guardados se quedan

    float progreso() const;  // de 0 a 1
    std::string estado() const;
    const std::filesystem::path& archivo() const { return archivo_; }

private:
    void empezar(int ancho, int alto, const std::filesystem::path& archivo);
    void prepararCuadro();
    void dibujarMuestra();
    void guardarMosaico();
    void terminarCuadro();
    int mosaicos() const;

    Trazador& trazador_;
    Lienzo mosaico_{GL_RGBA32F};  // suma de muestras: en 8 bits se perderían
    bool activo_ = false;
    std::filesystem::path archivo_, carpeta_;
    int ancho_ = 0, alto_ = 0;

    // Lo que falta: cuadros, mosaicos de este cuadro y muestras de este mosaico.
    Recorrido recorrido_;  // vacío si es una imagen
    int fps_ = 30, cuadros_ = 1;
    int cuadro_ = 0, indice_ = 0, muestra_ = 0;
    int lado_ = 1;  // muestras por lado del píxel
    Parametros parametros_;
    Camara camara_;
    std::vector<unsigned char> pixeles_;
    std::vector<float> suma_;

    // Comprimir un PNG tarda tanto como dibujarlo: se hace en otros hilos.
    std::deque<std::future<void>> escrituras_;
    std::future<void> union_;  // ffmpeg
};

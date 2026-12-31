#pragma once
#include <filesystem>

#include "Camara.h"
#include "Imagen.h"
#include "Parametros.h"
#include "Shader.h"

// Dibuja el shader sobre todo el lienzo activo, por franjas. Un solo dibujo que tarde demasiado puede
// hacer que el sistema dé por colgada la tarjeta gráfica.
void dibujarPorFranjas(int ancho, int alto);

// Qué parte de una imagen se dibuja: su tamaño completo y dónde cae la esquina del lienzo en ella.
struct Encuadre {
    int ancho = 0, alto = 0;
    float x = 0, y = 0;
};

class Trazador {
public:
    explicit Trazador(const std::filesystem::path& raiz);
    ~Trazador();

    // Dibuja la escena completa en un lienzo propio.
    void dibujar(const Parametros& parametros, const Camara& camara, int ancho, int alto);
    // Suma su luz a lo que ya hay en otro lienzo, que solo puede cubrir una parte de la imagen.
    void acumular(const Parametros& parametros, const Camara& camara, const Lienzo& destino, const Encuadre& encuadre);
    void recargar() { shader_.recargar(); }
    const Lienzo& lienzo() const { return lienzo_; }

private:
    void preparar(const Parametros& parametros, const Camara& camara, const Encuadre& encuadre, bool lineal);

    Shader shader_;
    Lienzo lienzo_{GL_RGBA8};
    GLuint cieloCerca_ = 0, cieloLejos_ = 0;
};

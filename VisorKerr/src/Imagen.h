#pragma once
#include <epoxy/gl.h>

#include <filesystem>
#include <vector>

// Textura de la tarjeta gráfica con su lienzo, para dibujar en ella en vez de en la ventana.
class Lienzo {
public:
    // formato: GL_RGBA8 para imágenes, GL_RGBA32F para guardar números sin redondear.
    explicit Lienzo(GLenum formato) : formato_(formato) {}
    ~Lienzo();
    Lienzo(const Lienzo&) = delete;
    Lienzo& operator=(const Lienzo&) = delete;

    void ajustar(int ancho, int alto);  // solo rehace la textura si cambió el tamaño
    GLuint id() const { return lienzo_; }
    int ancho() const { return ancho_; }
    int alto() const { return alto_; }

private:
    GLenum formato_;
    GLuint textura_ = 0, lienzo_ = 0;
    int ancho_ = 0, alto_ = 0;
};

// Lee una imagen a una textura. Devuelve 0 si no se pudo.
GLuint cargarTextura(const std::filesystem::path& archivo);

// Guarda en un PNG una imagen de 3 bytes por píxel, empezando por la fila de arriba. Lanza
// std::runtime_error si no se puede escribir.
void guardarPng(const std::vector<unsigned char>& pixeles, int ancho, int alto, const std::filesystem::path& archivo);

#include "Imagen.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image.h>
#include <stb_image_write.h>

#include <stdexcept>

Lienzo::~Lienzo() {
    glDeleteFramebuffers(1, &lienzo_);
    glDeleteTextures(1, &textura_);
}

void Lienzo::ajustar(int ancho, int alto) {
    if (ancho == ancho_ && alto == alto_) return;
    if (!lienzo_) {
        glGenFramebuffers(1, &lienzo_);
        glGenTextures(1, &textura_);
    }
    glBindTexture(GL_TEXTURE_2D, textura_);
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(formato_), ancho, alto, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, lienzo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textura_, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("la tarjeta no admite este tipo de lienzo");
    ancho_ = ancho;
    alto_ = alto;
}

GLuint cargarTextura(const std::filesystem::path& archivo) {
    int ancho = 0, alto = 0, canales = 0;
    stbi_set_flip_vertically_on_load(true);  // para OpenGL la primera fila es la de abajo
    unsigned char* pixeles = stbi_load(archivo.c_str(), &ancho, &alto, &canales, 3);
    if (!pixeles) return 0;
    GLuint textura = 0;
    glGenTextures(1, &textura);
    glBindTexture(GL_TEXTURE_2D, textura);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, ancho, alto, 0, GL_RGB, GL_UNSIGNED_BYTE, pixeles);
    stbi_image_free(pixeles);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);         // la longitud da la vuelta
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);  // la latitud no
    return textura;
}

void guardarPng(const std::vector<unsigned char>& pixeles, int ancho, int alto, const std::filesystem::path& archivo) {
    if (!stbi_write_png(archivo.c_str(), ancho, alto, 3, pixeles.data(), ancho * 3))
        throw std::runtime_error("no se pudo escribir " + archivo.string());
}

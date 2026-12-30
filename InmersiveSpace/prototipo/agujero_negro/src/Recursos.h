#pragma once

#include "raylib.h"

// Carga shaders/<nombre>.fs de la carpeta del ejecutable. Si falla, id = 0.
Shader cargarShader(const char* nombre);

// Destino de render en coma flotante: formato R16G16B16A16 o R32G32B32A32.
RenderTexture2D cargarDestino(int ancho, int alto, int formato);

// Pasa un shader por todos los píxeles del destino, sin mezclar con lo anterior.
// segunda: otra textura de entrada, en el uniform con ese nombre.
void pasada(const RenderTexture2D& destino, Shader shader, const Texture2D* fuente = nullptr,
            const Texture2D* segunda = nullptr, const char* nombreSegunda = "");

// Cielo procedural en un cubemap HDR con mipmaps. Se genera una vez, al empezar.
class Cielo {
public:
    static constexpr int kLado = 1024;

    Cielo();
    ~Cielo();
    Cielo(const Cielo&) = delete;
    Cielo& operator=(const Cielo&) = delete;
    unsigned int textura() const { return textura_; }  // 0 si no se pudo crear

private:
    unsigned int textura_ = 0;
};

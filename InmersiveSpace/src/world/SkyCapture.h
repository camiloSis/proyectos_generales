#pragma once

#include <functional>

#include "raylib.h"

// Copia del cielo en las seis caras de un cubo. Los rayos curvados por la
// gravedad pueden salir hacia cualquier lado, también detrás de la cámara.
class SkyCapture {
public:
    SkyCapture();
    ~SkyCapture();
    SkyCapture(const SkyCapture&) = delete;
    SkyCapture& operator=(const SkyCapture&) = delete;

    // draw pinta el fondo con la cámara de cada cara. rotation gira lo capturado.
    // No se puede llamar mientras se dibuja en otro destino.
    void capture(Vector3 eye, Quaternion rotation, const std::function<void(const Camera3D&)>& draw);
    Texture2D texture() const { return cube_; }

private:
    Texture2D cube_{};
    RenderTexture2D target_{};
};

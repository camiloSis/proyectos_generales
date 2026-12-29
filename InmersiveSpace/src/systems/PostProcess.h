#pragma once

#include <iterator>

#include "core/Config.h"
#include "raylib.h"

// Resplandor (bloom), compresión del brillo y suavizado de bordes.
// Si falta algún shader, el juego dibuja directo a la pantalla.
class PostProcess {
public:
    PostProcess();
    ~PostProcess();
    PostProcess(const PostProcess&) = delete;
    PostProcess& operator=(const PostProcess&) = delete;

    void begin(Color background);  // lo que se dibuje después recibe los efectos
    void setLevel(int level) { level_ = level; }  // índice de config::kRenderScales
    void end();                    // aplica los efectos y pinta la pantalla

private:
    void resize();
    void release();

    bool ready_ = false;
    int width_ = 0;  // de la ventana; la escena puede ser menor
    int height_ = 0;
    // Uno por resolución, creados de antemano para cambiar sin tirones.
    struct Targets {
        RenderTexture2D scene{};
        RenderTexture2D near[2]{};  // a un cuarto del tamaño
        RenderTexture2D far[2]{};   // a un dieciseisavo: halo amplio
        RenderTexture2D final{};
    };
    Targets targets_[std::size(config::kRenderScales)];
    int level_ = 0;
    Shader bright_{}, blur_{}, composite_{}, fxaa_{};
};

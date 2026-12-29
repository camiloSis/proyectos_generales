#pragma once

#include "raylib.h"

// Intención del jugador en un cuadro, ya independiente de teclas y mouse.
struct InputState {
    float yaw = 0.0f;       // radianes; positivo gira a la izquierda
    float pitch = 0.0f;     // radianes; positivo sube la nariz
    float strafe = 0.0f;    // -1 izquierda, 1 derecha
    float throttle = 0.0f;  // -1 frenar, 1 acelerar
    bool turbo = false;
    bool fire = false;
    bool freeFall = false;  // apaga o enciende el motor; dura un solo cuadro
};

class Input {
public:
    void captureMouse();
    void releaseMouse();
    InputState poll();

private:
    // El cursor salta al capturarlo o al recuperar el foco: esos cuadros se ignoran.
    int framesToSkip_ = 0;
};

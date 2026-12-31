#pragma once

#include "raylib.h"

// Intención del jugador en un cuadro, ya independiente de teclas y mouse.
struct InputState {
    float yaw = 0.0f;       // radianes; positivo gira a la izquierda
    float pitch = 0.0f;     // radianes; positivo sube la nariz
    float strafe = 0.0f;    // -1 izquierda, 1 derecha
    float throttle = 0.0f;  // -1 frenar, 1 acelerar
    float adjust = 0.0f;    // flechas izquierda (-1) y derecha (1): depende del escenario
    float resize = 0.0f;    // flechas abajo (-1) y arriba (1): depende del escenario
    bool turbo = false;
    bool fire = false;
    bool action = false;    // tecla E: depende del escenario; dura un solo cuadro
    bool mode = false;      // tecla R: depende del escenario; dura un solo cuadro
    bool probe = false;     // tecla G: depende del escenario; dura un solo cuadro
    bool flow = false;      // tecla C: depende del escenario; dura un solo cuadro
    bool map = false;       // tecla P: depende del escenario; dura un solo cuadro
    bool tapRight = false;  // toque corto de la D, que mantenida desplaza; dura un solo cuadro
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
    float rightHeld_ = -1.0f;  // segundos con la D pulsada; negativo: suelta
};

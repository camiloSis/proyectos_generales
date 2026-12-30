#pragma once

#include <vector>

#include "raylib.h"

// Nave sencilla de triángulos planos. Mira hacia -z y mide unos 2 de largo.
class Nave {
public:
    Nave();
    ~Nave();
    Nave(const Nave&) = delete;
    Nave& operator=(const Nave&) = delete;
    // Los tres ejes dan la orientación. estiramiento: cuántas veces más larga; adelgaza
    // a los lados. luz: dirección desde la que llega.
    void dibujar(Vector3 posicion, Vector3 derecha, Vector3 arriba, Vector3 atras, float estiramiento, Vector3 luz,
                 bool azul = false) const;
    // Llama azul del motor. fuerza: 0 a 1. Se dibuja después de la nave.
    void dibujarPropulsor(Vector3 posicion, Vector3 derecha, Vector3 arriba, Vector3 atras, float fuerza, float tiempo) const;

private:
    struct Triangulo {
        Vector3 a, b, c;
        Color color;
    };
    void cuadro(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color color);
    std::vector<Triangulo> triangulos_;
    Texture2D halo_{};
};

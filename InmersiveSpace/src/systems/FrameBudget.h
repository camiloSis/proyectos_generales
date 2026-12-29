#pragma once

// Decide con cuánto detalle dibujar para no perder cuadros. Baja un nivel si en
// un segundo se atrasan varios, y vuelve a subir tras un rato fluido.
class FrameBudget {
public:
    explicit FrameBudget(int levels) : levels_(levels) {}

    // frameTime y target en segundos. Devuelve el nivel: 0 es el mejor.
    int update(float frameTime, float target);
    int level() const { return level_; }

private:
    int levels_;
    int level_ = 0;
    int slow_ = 0;
    float window_ = 0.0f;     // tiempo contado en la ventana actual
    float smooth_ = 0.0f;     // tiempo sin atrasos
    float patience_ = 15.0f;  // cuánto esperar antes de probar un nivel mejor
    float sinceRaise_ = 1e6f;
};

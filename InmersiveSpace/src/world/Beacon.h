#pragma once

#include "raylib.h"

class ShipModel;

// Nave sonda que cae a un agujero negro: el color y el brillo de su luz cambian con el
// corrimiento g, como los de un cuerpo negro.
class Beacon {
public:
    static constexpr float kKelvin = 7000.0f;  // en reposo

    // Cómo se la ve en un instante.
    struct Look {
        float shift = 1.0f;  // g
        float flash = 0.0f;  // de 0 a 1, el pulso
        float roll = 0.0f;   // radianes que lleva girados sobre sí misma
    };

    Beacon();
    ~Beacon();
    Beacon(const Beacon&) = delete;
    Beacon& operator=(const Beacon&) = delete;

    // heading: hacia donde cae. De lejos se dibuja más grande.
    void draw(const ShipModel& ship, const Camera3D& view, Vector3 position, Vector3 heading, const Look& look) const;
    // De cerca y de medio lado, en un recuadro de la pantalla.
    void drawInset(const ShipModel& ship, Rectangle area, const Look& look) const;

    // Un cuerpo negro corrido se ve como otro, a la temperatura multiplicada por g.
    static Color color(float shift);
    // Valor en pantalla de una luz g^4 veces más intensa.
    static float brightness(float shift);

private:
    void drawFlash(const Camera3D& view, Vector3 position, float size, const Look& look) const;

    Texture2D glow_{};
    RenderTexture2D inset_{};
};

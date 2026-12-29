#pragma once

#include <vector>

#include "raylib.h"

// Dibujos disponibles en el atlas.
enum class SpriteShape { Soft = 0, Wisp0 = 1, Wisp1 = 2, Wisp2 = 3, Wisp3 = 4, Corona = 5 };

// Gas de nebulosas y estrellas de galaxias, hecho con manchas que miran a la cámara.
// Las posiciones son relativas al centro de la escena.
class SpriteCloud {
public:
    // Se dibujan en este orden: luz de fondo, polvo que la tapa y luz delantera.
    enum class Layer { Back, Dust, Front };

    SpriteCloud();
    ~SpriteCloud();
    SpriteCloud(const SpriteCloud&) = delete;
    SpriteCloud& operator=(const SpriteCloud&) = delete;

    void clear();
    void add(Vector3 position, float size, Color color, SpriteShape shape = SpriteShape::Soft, float rotation = 0.0f,
             Layer layer = Layer::Back);
    void draw(const Camera3D& camera, Vector3 center) const;
    // Mancha suelta, para halos.
    void drawGlow(const Camera3D& camera, Vector3 position, float size, Color color,
                  SpriteShape shape = SpriteShape::Soft, float rotation = 0.0f) const;

private:
    struct Sprite {
        Vector3 position;
        float size;  // radio
        float cosine, sine;
        Color color;
        SpriteShape shape;
    };

    std::vector<Sprite> layers_[3];
    Texture2D atlas_{};
};

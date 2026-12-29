#include "world/SoftDot.h"

Texture2D loadSoftDot() {
    Image image = GenImageGradientRadial(32, 32, 0.15f, WHITE, {255, 255, 255, 0});
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&texture);
    SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
    return texture;
}

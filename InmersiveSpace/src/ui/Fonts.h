#pragma once

#include <string>
#include <vector>

#include "raylib.h"

// Tipografías de la interfaz. Si faltan, usa la fuente incluida en raylib.
class Fonts {
public:
    Fonts();
    ~Fonts();
    Fonts(const Fonts&) = delete;
    Fonts& operator=(const Fonts&) = delete;

    void draw(const char* text, float x, float y, float size, Color color, bool bold = false) const;
    void drawCentered(const char* text, float centerX, float y, float size, Color color, bool bold = false) const;
    float width(const char* text, float size, bool bold = false) const;
    // Divide el texto en líneas que caben en maxWidth.
    std::vector<std::string> wrap(const std::string& text, float size, float maxWidth) const;

private:
    Font regular_{};
    Font bold_{};
};

#include "ui/Fonts.h"

#include <sstream>

#include "core/AssetManager.h"

namespace {

constexpr int kBaseSize = 48;

Font loadFont(const char* name) {
    const std::string file = assets::path(std::string("fonts/") + name);
    if (!FileExists(file.c_str())) {
        TraceLog(LOG_WARNING, "RECURSOS: falta '%s', se usa la fuente basica", file.c_str());
        return GetFontDefault();
    }
    std::vector<int> codepoints;
    for (int c = 32; c < 127; ++c) codepoints.push_back(c);
    for (int c = 160; c < 256; ++c) codepoints.push_back(c);  // acentos y signos del español
    for (const int c : {0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2026, 0x2248}) codepoints.push_back(c);
    Font font = LoadFontEx(file.c_str(), kBaseSize, codepoints.data(), static_cast<int>(codepoints.size()));
    GenTextureMipmaps(&font.texture);
    SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
    return font;
}

}  // namespace

Fonts::Fonts() : regular_(loadFont("OpenSans-Regular.ttf")), bold_(loadFont("OpenSans-SemiBold.ttf")) {}

Fonts::~Fonts() {
    UnloadFont(regular_);  // raylib ignora la fuente por defecto
    UnloadFont(bold_);
}

void Fonts::draw(const char* text, float x, float y, float size, Color color, bool bold) const {
    // Posición entera: el texto queda más nítido.
    const Vector2 position{static_cast<float>(static_cast<int>(x)), static_cast<float>(static_cast<int>(y))};
    DrawTextEx(bold ? bold_ : regular_, text, position, size, 0.0f, color);
}

void Fonts::drawCentered(const char* text, float centerX, float y, float size, Color color, bool bold) const {
    draw(text, centerX - width(text, size, bold) / 2.0f, y, size, color, bold);
}

float Fonts::width(const char* text, float size, bool bold) const {
    return MeasureTextEx(bold ? bold_ : regular_, text, size, 0.0f).x;
}

std::vector<std::string> Fonts::wrap(const std::string& text, float size, float maxWidth) const {
    std::vector<std::string> lines;
    std::istringstream words(text);
    std::string word, line;
    while (words >> word) {
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && width(candidate.c_str(), size) > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

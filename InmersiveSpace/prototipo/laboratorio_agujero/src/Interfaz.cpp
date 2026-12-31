#include "Interfaz.h"

#include <algorithm>
#include <cmath>
#include <vector>

Interfaz::Interfaz() {
    std::vector<int> letras;
    for (int c = 32; c < 127; ++c) letras.push_back(c);
    for (int c = 160; c < 256; ++c) letras.push_back(c);
    letras.push_back(0x2074);  // exponente 4
    const std::string archivo = std::string(GetApplicationDirectory()) + "fonts/OpenSans-Regular.ttf";
    fuente_ = FileExists(archivo.c_str()) ? LoadFontEx(archivo.c_str(), 48, letras.data(), static_cast<int>(letras.size())) : GetFontDefault();
    GenTextureMipmaps(&fuente_.texture);
    SetTextureFilter(fuente_.texture, TEXTURE_FILTER_TRILINEAR);
}

Interfaz::~Interfaz() {
    UnloadFont(fuente_);
}

void Interfaz::texto(const std::string& t, float x, float y, float tamano, Color color) const {
    DrawTextEx(fuente_, t.c_str(), {std::floor(x), std::floor(y)}, tamano, 0.0f, color);
}

void Interfaz::ajustado(const std::string& t, float x, float y, float tamano, float maximo, Color color) const {
    const float cabe = std::min(1.0f, maximo / std::max(ancho(t, tamano), 1.0f));
    texto(t, x, y + tamano * (1.0f - cabe) * 0.5f, tamano * cabe, color);
}

void Interfaz::centrado(const std::string& t, float x, float y, float tamano, Color color) const {
    texto(t, x - ancho(t, tamano) / 2.0f, y, tamano, color);
}

void Interfaz::derecha(const std::string& t, float x, float y, float tamano, Color color) const {
    texto(t, x - ancho(t, tamano), y, tamano, color);
}

float Interfaz::ancho(const std::string& t, float tamano) const {
    return MeasureTextEx(fuente_, t.c_str(), tamano, 0.0f).x;
}

bool Interfaz::boton(const std::string& t, Rectangle zona, bool destacado, float tamano) const {
    const bool encima = CheckCollisionPointRec(GetMousePosition(), zona);
    const Color fondo = destacado ? colores::kSonda : colores::kFondo;
    DrawRectangleRounded(zona, 0.28f, 8, encima ? ColorBrightness(fondo, destacado ? 0.15f : -0.08f) : fondo);
    if (!destacado) DrawRectangleRoundedLinesEx(zona, 0.28f, 8, 1.0f, colores::kLinea);
    const float cabe = std::min(tamano, tamano * (zona.width - 8.0f) / std::max(ancho(t, tamano), 1.0f));
    centrado(t, zona.x + zona.width / 2.0f, zona.y + (zona.height - cabe) / 2.0f, cabe, destacado ? WHITE : colores::kTexto);
    return encima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool Interfaz::tarjeta(Rectangle zona, bool elegida) const {
    const bool encima = CheckCollisionPointRec(GetMousePosition(), zona);
    DrawRectangleRounded(zona, 0.14f, 8, elegida || encima ? colores::kResalte : colores::kPanel);
    DrawRectangleRoundedLinesEx(zona, 0.14f, 8, elegida ? 3.0f : 1.0f, elegida || encima ? colores::kSonda : colores::kLinea);
    return encima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool Interfaz::interruptor(const std::string& t, Rectangle zona, bool encendido) const {
    const bool encima = CheckCollisionPointRec(GetMousePosition(), zona);
    const float y = zona.y + zona.height / 2.0f;
    DrawRectangleRounded({zona.x, y - 10.0f, 38.0f, 20.0f}, 1.0f, 12, encendido ? colores::kSonda : colores::kEje);
    DrawCircleV({zona.x + (encendido ? 28.0f : 10.0f), y}, 7.5f, WHITE);
    texto(t, zona.x + 46.0f, y - 9.0f, 17.0f, encima ? colores::kSonda : colores::kTexto);
    return encima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool Interfaz::deslizante(const char* nombre, const std::string& valor, Rectangle zona, double& magnitud, double minimo, double maximo) {
    texto(nombre, zona.x, zona.y, 17.0f, colores::kTenue);
    derecha(valor, zona.x + zona.width, zona.y, 17.0f, colores::kTexto);
    const float y = zona.y + 31.0f;
    const double tramo = std::log(maximo / minimo);
    const Vector2 raton = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(raton, {zona.x - 8.0f, y - 10.0f, zona.width + 16.0f, 20.0f})) agarrado_ = nombre;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) agarrado_ = nullptr;
    const bool movido = agarrado_ == nombre && (GetMouseDelta().x != 0.0f || IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
    if (movido) {
        const double parte = std::clamp(static_cast<double>((raton.x - zona.x) / zona.width), 0.0, 1.0);
        magnitud = minimo * std::exp(parte * tramo);
    }
    const float parte = static_cast<float>(std::clamp(std::log(magnitud / minimo) / tramo, 0.0, 1.0));
    DrawLineEx({zona.x, y}, {zona.x + zona.width, y}, 3.0f, colores::kLinea);
    DrawLineEx({zona.x, y}, {zona.x + zona.width * parte, y}, 3.0f, colores::kSonda);
    DrawCircleV({zona.x + zona.width * parte, y}, 7.0f, agarrado_ == nombre ? colores::kTexto : colores::kSonda);
    return movido;
}

std::string cifra(double valor, int significativas) {
    if (valor == 0.0) return "0";
    const double tamano = std::fabs(valor);
    if (tamano >= 1e12) return cifra(valor / 1e12, significativas) + " billones";
    if (tamano >= 1e6) return cifra(valor / 1e6, significativas) + " millones";
    const int enteras = static_cast<int>(std::floor(std::log10(tamano))) + 1;
    const bool minima = enteras < -3;
    std::string t = minima ? TextFormat("%.*e", significativas - 1, valor) : TextFormat("%.*f", std::max(significativas - enteras, 0), valor);
    std::replace(t.begin(), t.end(), '.', ',');
    if (minima) return t;
    // Espacio cada tres cifras, desde cinco.
    const std::size_t coma = std::min(t.find(','), t.size());
    if (enteras >= 5) {
        for (std::size_t i = coma; i > 3 + (valor < 0.0 ? 1u : 0u); i -= 3) t.insert(i - 3, " ");
    }
    return t;
}

std::string cantidad(double valor, const char* unidad, int significativas) {
    return cifra(valor, significativas) + (std::fabs(valor) >= 1e6 ? " de " : " ") + unidad;
}

std::string tiempoTexto(double segundos) {
    const double t = std::fabs(segundos);
    if (t == 0.0) return "0 s";
    if (std::isinf(t)) return "nunca";
    if (t < 1e-6) return cifra(segundos * 1e9) + " ns";
    if (t < 1e-3) return cifra(segundos * 1e6) + " µs";
    if (t < 1.0) return cifra(segundos * 1e3, 4) + " ms";
    return cifra(segundos, 4) + " s";
}

std::string distanciaTexto(double metros) {
    return metros < 1000.0 ? cantidad(metros, "m") : cantidad(metros / 1000.0, "km", 4);
}

#include "Menu.h"

#include <algorithm>
#include <string>

#include "Fisica.h"
#include "Sonda.h"

namespace {

struct Ejemplo {
    const char* nombre;
    double masa;
};
constexpr Ejemplo kEjemplos[]{{"Estelar", 10.0}, {"Intermedio", 2.0e4}, {"Supermasivo", 4.3e6}};

struct Opcion {
    const char* nombre;
    const char* detalle;
};
constexpr Opcion kVistas[]{{"1  A bordo", "Caes con la sonda"},
                           {"2  Observador lejano", "La sonda se apaga"},
                           {"3  Lateral", "La marea, de cerca"},
                           {"4  Todas a la vez", "Pantalla dividida"}};

std::string destino(double masa, double umbral) {
    const fisica::Agujero a{masa};
    const double r = fisica::radioRotura(a, Sonda::kLongitud, umbral * fisica::kGravedad), veces = r / a.radio();
    if (veces > 1.0) return "Se rompe fuera, a " + distanciaTexto(r);
    if (veces > Sonda::kFinal) return "Cruza entera; se rompe dentro, a " + cifra(veces, 2) + " r_s";
    return "Cruza entera";
}

// Un agujero con su disco y la sonda hecha trozos camino de él.
void dibujo(float x, float y) {
    DrawEllipse(static_cast<int>(x), static_cast<int>(y), 92.0f, 24.0f, {255, 196, 120, 255});
    DrawEllipse(static_cast<int>(x), static_cast<int>(y), 62.0f, 14.0f, {255, 226, 178, 255});
    DrawCircleV({x, y}, 34.0f, {255, 178, 92, 255});
    DrawCircleV({x, y}, 30.0f, {20, 24, 38, 255});
    for (int i = 0; i < 6; ++i) {
        const float t = static_cast<float>(i);
        DrawRectangleRounded({x - 250.0f + 23.0f * t + 1.2f * t * t, y - 4.0f + 0.4f * t, 17.0f + t, 9.0f - t}, 0.4f, 4, colores::kSonda);
    }
}

}  // namespace

Menu::Accion Menu::dibujar(const Interfaz& interfaz, Eleccion& eleccion, double umbral, double masaEnCurso) const {
    const float ancho = static_cast<float>(GetScreenWidth()), alto = static_cast<float>(GetScreenHeight());
    DrawRectangleGradientV(0, 0, GetScreenWidth(), GetScreenHeight(), {250, 252, 255, 255}, {214, 228, 247, 255});
    const float w = std::min(ancho - 80.0f, 980.0f), x = (ancho - w) / 2.0f;
    float y = std::max((alto - 566.0f) / 2.0f, 8.0f);
    interfaz.texto("Laboratorio de agujeros negros", x, y, 38.0f, colores::kTexto);
    interfaz.texto("Suelta una sonda de 2 m y mira cómo la marea la estira y la luz se apaga.", x, y + 46.0f, 18.0f, colores::kTenue);
    dibujo(x + w - 96.0f, y + 40.0f);
    y += 100.0f;

    constexpr float kHueco = 14.0f;
    const auto paso = [&](const char* titulo) {
        interfaz.texto(titulo, x, y, 21.0f, colores::kTexto);
        y += 32.0f;
    };
    paso("1. Elige el agujero");
    const float tercio = (w - 2.0f * kHueco) / 3.0f;
    for (int i = 0; i < 3; ++i) {
        const Ejemplo& e = kEjemplos[i];
        const Rectangle zona{x + (tercio + kHueco) * static_cast<float>(i), y, tercio, 88.0f};
        if (interfaz.tarjeta(zona, eleccion.masa == e.masa)) eleccion.masa = e.masa;
        interfaz.texto(e.nombre, zona.x + 16.0f, zona.y + 9.0f, 21.0f, colores::kTexto);
        interfaz.texto(cantidad(e.masa, "soles"), zona.x + 16.0f, zona.y + 35.0f, 17.0f, colores::kSonda);
        interfaz.ajustado(destino(e.masa, umbral), zona.x + 16.0f, zona.y + 59.0f, 16.0f, tercio - 32.0f, colores::kTenue);
    }
    y += 104.0f;

    paso("2. Elige desde dónde mirar");
    const float cuarto = (w - 3.0f * kHueco) / 4.0f;
    for (int i = 0; i < 4; ++i) {
        const Rectangle zona{x + (cuarto + kHueco) * static_cast<float>(i), y, cuarto, 64.0f};
        if (interfaz.tarjeta(zona, static_cast<int>(eleccion.vista) == i) || IsKeyPressed(KEY_ONE + i)) eleccion.vista = static_cast<Vista>(i);
        interfaz.ajustado(kVistas[i].nombre, zona.x + 14.0f, zona.y + 9.0f, 18.0f, cuarto - 28.0f, colores::kTexto);
        interfaz.ajustado(kVistas[i].detalle, zona.x + 14.0f, zona.y + 35.0f, 15.0f, cuarto - 28.0f, colores::kTenue);
    }
    y += 80.0f;

    paso("3. Opciones");
    if (interfaz.interruptor("Lente gravitacional (L)", {x, y, 260.0f, 30.0f}, eleccion.lente) || IsKeyPressed(KEY_L)) eleccion.lente = !eleccion.lente;
    if (interfaz.interruptor("Disco de acreción (D)", {x + 290.0f, y, 240.0f, 30.0f}, eleccion.disco) || IsKeyPressed(KEY_D)) eleccion.disco = !eleccion.disco;
    y += 50.0f;

    Accion accion = Accion::Nada;
    float bx = x;
    // Se destaca lo que hace falta pulsar: con otro agujero elegido, soltar otra sonda.
    const bool enCurso = masaEnCurso > 0.0, otro = !enCurso || eleccion.masa != masaEnCurso;
    if (enCurso) {
        if (interfaz.boton("Continuar (Esc)", {bx, y, 210.0f, 48.0f}, !otro, 20.0f) || IsKeyPressed(KEY_ESCAPE)) accion = Accion::Continuar;
        bx += 224.0f;
    }
    if (interfaz.boton(enCurso ? "Soltar otra (Enter)" : "Soltar la sonda (Enter)", {bx, y, 250.0f, 48.0f}, otro, 20.0f) || IsKeyPressed(KEY_ENTER)) accion = Accion::Empezar;
    if (interfaz.boton("Salir", {x + w - 120.0f, y, 120.0f, 48.0f}, false, 20.0f)) accion = Accion::Salir;
    y += 64.0f;
    interfaz.ajustado("Durante la caída:  Espacio, pausa  ·  R, reiniciar  ·  flechas, masa y ritmo  ·  V, otra vista  ·  M o Esc, este menú", x, y, 16.0f, w, colores::kTenue);
    return accion;
}

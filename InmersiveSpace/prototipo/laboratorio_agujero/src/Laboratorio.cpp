#include "Laboratorio.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

constexpr float kPanel = 330.0f;
constexpr double kPliegue = 2.6;  // en automático, segundos en que el tiempo que falta se divide por e
constexpr double kLento = 1e-7, kRapido = 100.0;
constexpr double kGiroMaximo = 6.0;  // r_s/c por segundo: más deprisa el disco solo parpadearía
constexpr double kCiclo = 60.0;      // el del dibujo del disco en el shader
constexpr double kUmbralMinimo = 0.1, kUmbralMaximo = 1e5;

const char* nombre(Estado e) {
    switch (e) {
        case Estado::Entera: return "Entera";
        case Estado::Estirandose: return "Estirándose";
        case Estado::Rota: return "Rota";
        case Estado::Dentro: return "Dentro del horizonte";
    }
    return "";
}

Color color(Estado e) {
    switch (e) {
        case Estado::Entera: return colores::kSonda;
        case Estado::Estirandose: return colores::kAviso;
        case Estado::Rota: return colores::kPeligro;
        case Estado::Dentro: return colores::kHorizonte;
    }
    return colores::kTexto;
}

std::string ritmoTexto(double ritmo) {
    if (ritmo > 0.95 && ritmo < 1.05) return "tiempo real";
    return ritmo < 1.0 ? cifra(1.0 / ritmo) + " veces más lento" : cifra(ritmo) + " veces más rápido";
}

}  // namespace

Laboratorio::Laboratorio(const Trazador& trazador) : trazador_(trazador) {
    reiniciar();
}

void Laboratorio::reiniciar() {
    sonda_.reiniciar({masa_}, umbral_);
    observador_.reiniciar({masa_}, umbral_);
    lateral_.reiniciar();
}

double Laboratorio::ritmo() const {
    return automatico_ ? sonda_.restante() / kPliegue * rapidez_ : ritmoManual_;
}

double Laboratorio::ritmoLejano() const {
    return automatico_ ? observador_.escalaDeTiempo() / kPliegue * rapidez_ : ritmoManual_;
}

Rectangle Laboratorio::zona(Vista vista) const {
    const float ancho = static_cast<float>(GetScreenWidth()) - kPanel, alto = static_cast<float>(GetScreenHeight());
    if (vista_ == vista) return {kPanel, 0.0f, ancho, alto};
    if (vista_ != Vista::Dividida) return {};
    // A la izquierda la lateral; a la derecha, a bordo encima del observador lejano.
    const float mitad = std::floor(ancho / 2.0f), medio = std::floor(alto * 0.46f);
    if (vista == Vista::Lateral) return {kPanel, 0.0f, mitad - 1.0f, alto};
    if (vista == Vista::ABordo) return {kPanel + mitad + 1.0f, 0.0f, ancho - mitad - 1.0f, medio - 1.0f};
    return {kPanel + mitad + 1.0f, medio + 1.0f, ancho - mitad - 1.0f, alto - medio - 1.0f};
}

Ajustes Laboratorio::ajustes(bool lejos) const {
    return {suave(0.0f, 1.0f, lenteVisible_), disco_, static_cast<float>(std::fmod(giroDisco_[lejos ? 1 : 0], kCiclo))};
}

void Laboratorio::cambiarRitmo() {
    // El manual empieza al ritmo que llevaba.
    if (automatico_) ritmoManual_ = std::clamp(vista_ == Vista::Lejana ? ritmoLejano() : ritmo(), kLento, kRapido);
    automatico_ = !automatico_;
}

void Laboratorio::abrirMenu() {
    eleccion_ = {masa_, vista_, lente_, disco_};
    enMenu_ = menuNuevo_ = true;
}

void Laboratorio::dibujarMenu() {
    const Menu::Accion accion = menu_.dibujar(interfaz_, eleccion_, umbral_, empezada_ ? masa_ : 0.0);
    // La pulsación que lo abrió no debe cerrarlo.
    if (std::exchange(menuNuevo_, false) || accion == Menu::Accion::Nada) return;
    salir_ = accion == Menu::Accion::Salir;
    vista_ = eleccion_.vista;
    lente_ = eleccion_.lente;
    disco_ = eleccion_.disco;
    if (accion == Menu::Accion::Empezar) {
        masa_ = eleccion_.masa;
        pausa_ = false;
        reiniciar();
    }
    empezada_ = true;
    enMenu_ = false;
}

void Laboratorio::leerTeclas(float dt) {
    if (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE)) {
        abrirMenu();
        return;
    }
    if (IsKeyPressed(KEY_SPACE)) pausa_ = !pausa_;
    if (IsKeyPressed(KEY_R)) reiniciar();
    if (IsKeyPressed(KEY_V)) vista_ = static_cast<Vista>((static_cast<int>(vista_) + 1) % static_cast<int>(Vista::Total));
    for (int i = 0; i < static_cast<int>(Vista::Total); ++i) {
        if (IsKeyPressed(KEY_ONE + i)) vista_ = static_cast<Vista>(i);
    }
    if (IsKeyPressed(KEY_L)) lente_ = !lente_;
    if (IsKeyPressed(KEY_D)) disco_ = !disco_;
    if (IsKeyPressed(KEY_A)) cambiarRitmo();
    const auto sentido = [](int mas, int menos) { return (IsKeyDown(mas) ? 1.0 : 0.0) - (IsKeyDown(menos) ? 1.0 : 0.0); };
    if (const double s = sentido(KEY_UP, KEY_DOWN); s != 0.0) {
        const double factor = std::exp(s * 2.0 * static_cast<double>(dt));
        if (automatico_) rapidez_ = std::clamp(rapidez_ * factor, 0.02, 20.0);
        else ritmoManual_ = std::clamp(ritmoManual_ * factor, kLento, kRapido);
    }
    if (const double s = sentido(KEY_RIGHT, KEY_LEFT); s != 0.0) {
        masa_ = std::clamp(masa_ * std::exp(s * 3.0 * static_cast<double>(dt)), fisica::kMasaMinima, fisica::kMasaMaxima);
        reiniciar();
    }
}

void Laboratorio::actualizar(float dt) {
    if (enMenu_) return;
    leerTeclas(dt);
    if (enMenu_) return;
    if (!pausa_) {
        sonda_.avanzar(ritmo() * static_cast<double>(dt));
        observador_.avanzar(ritmoLejano() * static_cast<double>(dt));
        const double unidad = sonda_.agujero().radio() / fisica::kLuz;
        giroDisco_[0] += std::min(ritmo() / unidad, kGiroMaximo) * static_cast<double>(dt);
        giroDisco_[1] += std::min(ritmoLejano() / unidad, kGiroMaximo) * static_cast<double>(dt);
    }
    lenteVisible_ = std::clamp(lenteVisible_ + (lente_ ? 2.0f : -2.0f) * dt, 0.0f, 1.0f);
    lateral_.actualizar(sonda_, dt);
}

void Laboratorio::preparar(double masa, double umbral, double r, Vista vista, bool lente, bool disco) {
    lente_ = lente;
    lenteVisible_ = lente ? 1.0f : 0.0f;
    disco_ = disco;
    vista_ = vista;
    masa_ = masa;
    umbral_ = umbral;
    reiniciar();
    sonda_.avanzar(std::max(sonda_.restante() - fisica::tiempoRestante(sonda_.agujero(), r), 0.0));
    // El observador, a la hora en que ve eso mismo; o, si ya cruzó, cuando casi se ha apagado.
    const double llegada = observador_.llegada(r);
    observador_.avanzar(std::isinf(llegada) ? observador_.llegada(sonda_.agujero().radio() * 1.02) : llegada);
    lateral_.actualizar(sonda_, 100.0f);
    pausa_ = true;
}

void Laboratorio::ejecutar() {
    abrirMenu();
    SetExitKey(KEY_NULL);  // Esc abre el menú
    while (!WindowShouldClose() && !salir_) {
        actualizar(std::min(GetFrameTime(), 0.1f));
        dibujarEscenas();
        BeginDrawing();
        dibujar();
        EndDrawing();
    }
}

void Laboratorio::dibujarEscenas() {
    if (enMenu_) return;
    const auto seVe = [&](Vista v) { return vista_ == v || vista_ == Vista::Dividida; };
    if (seVe(Vista::ABordo)) aBordo_.preparar(trazador_, sonda_, ajustes(false), zona(Vista::ABordo));
    if (seVe(Vista::Lejana)) lejana_.preparar(trazador_, observador_, ajustes(true), zona(Vista::Lejana));
}

void Laboratorio::dibujar() {
    ClearBackground(colores::kLinea);
    if (enMenu_) {
        dibujarMenu();
        return;
    }
    const auto seVe = [&](Vista v) { return vista_ == v || vista_ == Vista::Dividida; };
    if (seVe(Vista::Lateral)) lateral_.dibujar(interfaz_, sonda_, zona(Vista::Lateral));
    if (seVe(Vista::ABordo)) aBordo_.dibujar(interfaz_, sonda_, ajustes(false), zona(Vista::ABordo));
    if (seVe(Vista::Lejana)) lejana_.dibujar(interfaz_, observador_, ajustes(true), zona(Vista::Lejana));
    dibujarPanel({0.0f, 0.0f, kPanel, static_cast<float>(GetScreenHeight())});
}

void Laboratorio::dibujarPanel(Rectangle area) {
    DrawRectangleRec(area, colores::kPanel);
    const float x = area.x + 20.0f, ancho = area.width - 40.0f;
    float y = area.y + 14.0f;
    interfaz_.texto("Laboratorio", x, y, 24.0f, colores::kTexto);
    if (interfaz_.boton("Menú (M)", {x + ancho - 94.0f, y - 1.0f, 94.0f, 28.0f}, false)) {
        abrirMenu();
    }
    y += 36.0f;
    // Botones repartidos a lo ancho.
    const auto parte = [&](int i, int total) {
        const float w = (ancho - 6.0f * static_cast<float>(total - 1)) / static_cast<float>(total);
        return Rectangle{x + (w + 6.0f) * static_cast<float>(i), y, w, 28.0f};
    };
    const char* nombres[]{"A bordo", "Lejos", "Lateral", "Todas"};
    for (int i = 0; i < 4; ++i) {
        if (interfaz_.boton(nombres[i], parte(i, 4), static_cast<int>(vista_) == i, 15.0f)) vista_ = static_cast<Vista>(i);
    }
    y += 36.0f;

    if (interfaz_.deslizante("Masa (flechas izq./der.)", cantidad(masa_, "soles"), {x, y, ancho, 40.0f}, masa_, fisica::kMasaMinima, fisica::kMasaMaxima)) reiniciar();
    y += 48.0f;
    if (interfaz_.deslizante("Umbral de rotura", cifra(umbral_) + " g", {x, y, ancho, 40.0f}, umbral_, kUmbralMinimo, kUmbralMaximo)) reiniciar();
    y += 48.0f;
    if (automatico_) {
        interfaz_.deslizante("Ritmo automático (arriba/abajo)", "x" + cifra(rapidez_, 2), {x, y, ancho, 40.0f}, rapidez_, 0.02, 20.0);
    } else {
        interfaz_.deslizante("Ritmo manual (arriba/abajo)", "", {x, y, ancho, 40.0f}, ritmoManual_, kLento, kRapido);
    }
    y += 42.0f;
    if (interfaz_.boton(pausa_ ? "Seguir" : "Pausa", parte(0, 3), pausa_, 15.0f)) pausa_ = !pausa_;
    if (interfaz_.boton("Reiniciar", parte(1, 3), false, 15.0f)) reiniciar();
    if (interfaz_.boton(automatico_ ? "Ritmo auto" : "Ritmo manual", parte(2, 3), automatico_, 15.0f)) cambiarRitmo();
    y += 34.0f;
    if (interfaz_.interruptor("Lente", {x, y, 130.0f, 26.0f}, lente_)) lente_ = !lente_;
    if (interfaz_.interruptor("Disco", {x + ancho / 2.0f, y, 130.0f, 26.0f}, disco_)) disco_ = !disco_;
    y += 30.0f;
    // En la vista lejana manda lo que ve el observador, con su propio ritmo.
    const bool lejos = vista_ == Vista::Lejana;
    const Sonda& sonda = lejos ? observador_.vista() : sonda_;
    interfaz_.texto(pausa_ ? std::string("En pausa") : sonda.terminada() ? std::string("Fin: pulsa R") : "Cámara: " + ritmoTexto(lejos ? ritmoLejano() : ritmo()), x, y, 16.0f, colores::kAviso);
    y += 24.0f;

    const Estado estado = sonda.estado();
    DrawRectangleRounded({x, y, ancho, 50.0f}, 0.2f, 6, Fade(color(estado), 0.16f));
    interfaz_.texto(nombre(estado), x + 14.0f, y + 4.0f, 22.0f, color(estado));
    const std::string trozos = sonda.rotura() > 0.0 ? "en " + std::to_string(sonda.trozos().size()) + " trozos" : std::string("en una pieza");
    interfaz_.texto(lejos ? trozos + ", según la luz que llega" : trozos, x + 14.0f, y + 28.0f, 15.0f, colores::kTenue);
    y += 57.0f;

    // Las filas se reparten el alto que queda.
    const float salto = std::clamp((area.height - y - 6.0f) / 11.0f, 18.0f, 25.0f), letra = std::min(17.0f, salto - 2.0f);
    const auto fila = [&](const char* que, const std::string& valor, Color c = colores::kTexto) {
        interfaz_.texto(que, x, y, letra, colores::kTenue);
        interfaz_.derecha(valor, x + ancho, y, letra, c);
        y += salto;
    };
    const double rs = sonda.agujero().radio(), r = lejos ? rs * (1.0 + observador_.altura()) : sonda.r();
    fila("Radio r_s", distanciaTexto(rs));
    fila("Distancia r", distanciaTexto(r));
    fila("", cifra(r / rs, 4) + " r_s");
    fila("Velocidad de caída", cifra(fisica::beta(sonda.agujero(), r), 3) + " c");
    fila("Marea entre extremos", cantidad(sonda.marea(), "g"));
    fila("Largo de punta a punta", distanciaTexto(sonda.extension()));
    // Hacia fuera solo sale luz antes del horizonte.
    const double g = lejos ? observador_.g() : Observador::corrimiento(sonda.agujero(), r);
    fila("Corrimiento g", g > 0.0 ? cifra(g) : std::string("no sale luz"), colores::kAviso);
    fila("Reloj de la sonda", tiempoTexto(sonda.reloj()));
    fila("Reloj del observador", tiempoTexto(lejos ? observador_.reloj() : observador_.llegada(r)));
    if (vista_ == Vista::Dividida) {
        fila("El observador va por", tiempoTexto(observador_.reloj()));
        fila("  y ve g =", cifra(observador_.g()), colores::kAviso);
    }
}

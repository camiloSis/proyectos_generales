#include "Demo.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "Fisica.h"
#include "raymath.h"

namespace {

constexpr double kDuracionE = 7.0;     // segundos reales para que el tiempo restante baje a 1/e
constexpr double kRitmoFijo = 200.0;   // en los modos libre y quieto
constexpr float kSensibilidad = 0.0022f;
constexpr float kCabeceoMaximo = 1.5f;
constexpr float kImpulso = 0.45f;      // velocidad del vuelo libre: fracción de r por segundo
constexpr float kTurbo = 3.0f;
constexpr float kRadioMaximo = 60.0f;
constexpr float kDuracionEstela = 0.09f;  // segundos
constexpr float kDistanciaNave = 3.6f;
constexpr float kBajadaNave = 1.15f;
constexpr Color kClaro{232, 238, 250, 255};
constexpr Color kGris{158, 170, 196, 255};
constexpr Color kAviso{255, 178, 92, 255};
constexpr Color kFondo{6, 9, 18, 175};
constexpr const char* kLetras =
    " !\"#%&'()*+,-./0123456789:;<=>?ABCDEFGHIJKLMNOPQRSTUVWXYZ[]_abcdefghijklmnopqrstuvwxyz"
    "áéíóúñÁÉÍÓÚÑ°×βτ·";

const char* tiempo(double segundos) {
    if (segundos < 10.0) return TextFormat("%.2f s", segundos);
    if (segundos < 60.0) return TextFormat("%.1f s", segundos);
    const int total = static_cast<int>(segundos);
    return TextFormat("%d min %02d s", total / 60, total % 60);
}

// Cerca del agujero la sombra ocupa más de media vista: el campo se abre para que
// quede cielo a la vista. Depende solo de r, así que no hay saltos.
float campoDeVision(float r) {
    const float t = std::clamp((1.8f - r) / 1.5f, 0.0f, 1.0f);
    return 70.0f + 30.0f * t * t * (3.0f - 2.0f * t);
}

// En el modo cinematográfico el observador quieto ve una sombra mayor: se abre antes y más.
float campoCine(float r) {
    const float t = std::clamp((5.0f - r) / 4.7f, 0.0f, 1.0f);
    return 70.0f + 42.0f * t * t * (3.0f - 2.0f * t);
}

Vector3 rumboADireccion(float rumbo, float altura) {
    return {std::sin(rumbo) * std::cos(altura), std::sin(altura), -std::cos(rumbo) * std::cos(altura)};
}

float acercar(float desde, float hasta, float parte) {
    return desde + std::remainder(hasta - desde, 2.0f * PI) * parte;
}

}  // namespace

Demo::Demo(const Trazador& trazador) : trazador_(trazador) {
    int cantidad = 0;
    int* letras = LoadCodepoints(kLetras, &cantidad);
    const std::string archivo = std::string(GetApplicationDirectory()) + "fonts/OpenSans-Regular.ttf";
    if (FileExists(archivo.c_str())) fuente_ = LoadFontEx(archivo.c_str(), 40, letras, cantidad);
    UnloadCodepoints(letras);
    fuentePropia_ = fuente_.texture.id != 0 && fuente_.texture.id != GetFontDefault().texture.id;
    if (!fuentePropia_) fuente_ = GetFontDefault();
    SetTextureFilter(fuente_.texture, TEXTURE_FILTER_BILINEAR);
    reiniciar();
}

Demo::~Demo() {
    if (escena_.id != 0) UnloadRenderTexture(escena_);
    if (fuentePropia_) UnloadFont(fuente_);
}

Vista Demo::mirar(Vector3 afuera, float r, float giro, float cabeceo, bool estatico) {
    Vista vista;
    Vector3 derecha = Vector3CrossProduct({0.0f, 1.0f, 0.0f}, afuera);
    // Justo sobre el eje del disco no hay una derecha natural.
    derecha = Vector3Length(derecha) > 1e-4f ? Vector3Normalize(derecha) : Vector3{1.0f, 0.0f, 0.0f};
    const Vector3 arriba = Vector3CrossProduct(afuera, derecha);
    const Vector3 plano = Vector3Negate(afuera) * std::cos(giro) + derecha * std::sin(giro);
    vista.posicion = afuera * r;
    vista.frente = plano * std::cos(cabeceo) + arriba * std::sin(cabeceo);
    vista.arriba = arriba * std::cos(cabeceo) - plano * std::sin(cabeceo);
    vista.derecha = Vector3CrossProduct(vista.frente, vista.arriba);
    vista.estatico = estatico;
    vista.campoVertical = estatico ? 70.0f : campoDeVision(r);
    return vista;
}

void Demo::aplicarCine(Vista& vista) {
    const float r = Vector3Length(vista.posicion);
    vista.cine = true;
    vista.doppler = false;
    if (vista.estatico) return;
    vista.quietud = static_cast<float>(fisica::quietud(static_cast<double>(r)));
    vista.campoVertical = campoCine(r);
}

float Demo::campo(float r) const {
    return cine_ ? campoCine(r) : campoDeVision(r);
}

double Demo::sombra(double r) const {
    return cine_ ? fisica::sombraCine(r) : fisica::sombraEnCaida(r);
}

void Demo::reiniciar() {
    pausa_ = false;
    afuera_ = kSalida;
    giro_ = 0.0f;
    cabeceo_ = 0.0f;
    restante_ = fisica::tiempoHastaSingularidad(kInicio);
    posicion_ = kSalida * kInicio;
    velocidad_ = {};
    apuntarAlCentro();
}

void Demo::apuntarAlCentro() {
    const Vector3 frente = Vector3Negate(Vector3Normalize(posicion_));
    rumbo_ = rumboCamara_ = std::atan2(frente.x, -frente.z);
    altura_ = alturaCamara_ = std::asin(std::clamp(frente.y, -1.0f, 1.0f));
}

void Demo::cambiarVuelo() {
    if (modo_ != Modo::Libre) {
        // Se toma el control en el mismo sitio y con la misma mirada.
        const bool volteado = mirarAtras_;
        mirarAtras_ = false;
        const Vista vista = vistaActual();
        mirarAtras_ = volteado;
        posicion_ = vista.posicion;
        velocidad_ = {};
        rumbo_ = rumboCamara_ = std::atan2(vista.frente.x, -vista.frente.z);
        altura_ = alturaCamara_ = std::clamp(std::asin(std::clamp(vista.frente.y, -1.0f, 1.0f)), -kCabeceoMaximo, kCabeceoMaximo);
        modo_ = Modo::Libre;
        pausa_ = false;
        return;
    }
    // La caída sigue desde donde está la nave.
    const double r = radio();
    afuera_ = Vector3Normalize(posicion_);
    restante_ = fisica::tiempoHastaSingularidad(r);
    modo_ = Modo::Fisico;
    const Vista base = mirar(afuera_, 1.0f, 0.0f, 0.0f, false);
    const Vector3 frente = rumboADireccion(rumboCamara_, alturaCamara_);
    giro_ = std::atan2(Vector3DotProduct(frente, base.derecha), Vector3DotProduct(frente, base.frente));
    cabeceo_ = std::asin(std::clamp(Vector3DotProduct(frente, base.arriba), -1.0f, 1.0f));
    cabeceo_ -= asistencia();
}

double Demo::radio() const {
    if (modo_ == Modo::Libre) return static_cast<double>(Vector3Length(posicion_));
    return modo_ == Modo::Quieto ? static_cast<double>(radioQuieto_) : fisica::radioConTiempo(restante_);
}

double Demo::ritmo() const {
    // En la caída, lejos pasan minutos por segundo y cerca del final hay cámara lenta. Con
    // un ritmo fijo, del horizonte al centro sería un parpadeo.
    const double base = modo_ == Modo::Fisico ? restante_ * fisica::kSegundosPorUnidad / kDuracionE : kRitmoFijo;
    return rapidez_ * base;
}

float Demo::asistencia() const {
    if (modo_ != Modo::Fisico) return 0.0f;
    const float r = static_cast<float>(radio());
    const float medio = campo(r) * DEG2RAD * 0.5f;
    const float borde = static_cast<float>(sombra(static_cast<double>(r)));
    // Al mirar hacia otro lado la ayuda desaparece poco a poco.
    return std::max(borde - 0.6f * medio, 0.0f) * std::max(std::cos(giro_), 0.0f);
}

Vista Demo::vistaActual() const {
    Vista vista;
    if (modo_ != Modo::Libre) {
        const float cabeceo = std::clamp(cabeceo_ + asistencia(), -kCabeceoMaximo, kCabeceoMaximo);
        vista = mirar(afuera_, static_cast<float>(radio()), mirarAtras_ ? giro_ + PI : giro_, mirarAtras_ ? -cabeceo : cabeceo,
                     modo_ == Modo::Quieto);
    } else {
        vista.posicion = posicion_;
        vista.frente = rumboADireccion(rumboCamara_, alturaCamara_);
        vista.derecha = {std::cos(rumboCamara_), 0.0f, std::sin(rumboCamara_)};
        vista.arriba = Vector3CrossProduct(vista.derecha, vista.frente);
        if (mirarAtras_) {
            vista.frente = Vector3Negate(vista.frente);
            vista.derecha = Vector3Negate(vista.derecha);
        }
        vista.campoVertical = campoDeVision(static_cast<float>(radio()));
    }
    if (cine_) aplicarCine(vista);
    return vista;
}

bool Demo::ejecutar() {
    if (!posproceso_.listo()) return false;
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    SetWindowMinSize(800, 450);
    DisableCursor();
    while (!WindowShouldClose() && !IsKeyPressed(KEY_Q)) {
        const float dt = std::min(GetFrameTime(), 0.1f);
        leerControles(dt);
        avanzar(dt);
        dibujar();
    }
    return true;
}

void Demo::leerControles(float dt) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        raton_ = !raton_;
        raton_ ? DisableCursor() : EnableCursor();
    }
    if (raton_) {
        const Vector2 mover = GetMouseDelta();
        float& giro = modo_ == Modo::Libre ? rumbo_ : giro_;
        float& cabeceo = modo_ == Modo::Libre ? altura_ : cabeceo_;
        giro = std::remainder(giro + mover.x * kSensibilidad, 2.0f * PI);
        cabeceo = std::clamp(cabeceo - mover.y * kSensibilidad, -kCabeceoMaximo, kCabeceoMaximo);
    }
    mirarAtras_ = IsKeyDown(KEY_V);
    if (IsKeyPressed(KEY_C)) cine_ = !cine_;
    if (IsKeyPressed(KEY_F)) cambiarVuelo();
    if (IsKeyPressed(KEY_E)) {
        if (modo_ == Modo::Quieto) {
            modo_ = Modo::Fisico;
        } else {
            radioQuieto_ = std::clamp(static_cast<float>(radio()), 1.05f, kInicio);
            if (modo_ == Modo::Libre) {
                cambiarVuelo();
            }
            modo_ = Modo::Quieto;
        }
    }
    if (IsKeyPressed(KEY_SPACE)) pausa_ = !pausa_;
    if (IsKeyPressed(KEY_R)) reiniciar();
    if (IsKeyPressed(KEY_T)) doppler_ = !doppler_;
    if (IsKeyPressed(KEY_ONE)) calidad_ = 0;
    if (IsKeyPressed(KEY_TWO)) calidad_ = 1;
    if (IsKeyPressed(KEY_THREE)) calidad_ = 2;
    const bool sube = IsKeyDown(KEY_UP) || IsKeyDown(KEY_RIGHT), baja = IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_LEFT);
    if (sube != baja) rapidez_ = std::clamp(rapidez_ * std::exp((sube ? 1.4 : -1.4) * static_cast<double>(dt)), 0.05, 20.0);
    if (modo_ == Modo::Quieto) radioQuieto_ = std::clamp(radioQuieto_ * std::exp(-GetMouseWheelMove() * 0.08f), 1.01f, 60.0f);
}

void Demo::volar(float dt) {
    const Vector3 frente = rumboADireccion(rumbo_, altura_);
    const Vector3 derecha{std::cos(rumbo_), 0.0f, std::sin(rumbo_)};
    const float avance = static_cast<float>(IsKeyDown(KEY_W)) - static_cast<float>(IsKeyDown(KEY_S));
    const float lateral = static_cast<float>(IsKeyDown(KEY_D)) - static_cast<float>(IsKeyDown(KEY_A));
    Vector3 orden = frente * avance + derecha * lateral;
    if (Vector3Length(orden) > 1.0f) orden = Vector3Normalize(orden);
    const bool turbo = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    // Más despacio cerca del centro, para poder maniobrar.
    const float limite = kImpulso * std::clamp(Vector3Length(posicion_), 0.3f, 30.0f) * (turbo ? kTurbo : 1.0f);
    velocidad_ = Vector3Lerp(velocidad_, orden * limite, 1.0f - std::exp(-4.0f * dt));
    posicion_ += velocidad_ * dt;

    const float r = Vector3Length(posicion_);
    if (r < kFinal || r > kRadioMaximo) {
        // En los límites resbala: se quita la parte de la velocidad que los atraviesa.
        const Vector3 afuera = r > 1e-6f ? posicion_ * (1.0f / r) : Vector3Negate(frente);
        posicion_ = afuera * std::clamp(r, kFinal, kRadioMaximo);
        velocidad_ -= afuera * Vector3DotProduct(velocidad_, afuera);
    }

    const float sigue = 1.0f - std::exp(-9.0f * dt);
    const float vuelta = std::remainder(rumbo_ - rumboCamara_, 2.0f * PI);
    alabeo_ += (std::clamp(-vuelta * 2.0f - lateral * 0.35f, -0.8f, 0.8f) - alabeo_) * (1.0f - std::exp(-7.0f * dt));
    rumboCamara_ = acercar(rumboCamara_, rumbo_, sigue);
    alturaCamara_ += (altura_ - alturaCamara_) * sigue;
}

void Demo::medirEstelas(float dt) {
    const Vista vista = vistaActual();
    const float r = std::max(Vector3Length(vista.posicion), 0.3f);
    Vector3 giro{}, avance{};
    // Un cambio brusco (tecla V, reinicio) no es movimiento.
    if (dt > 0.0f && Vector3DotProduct(vista.frente, anterior_.frente) > 0.5f) {
        const Vector3 doble = Vector3CrossProduct(anterior_.frente, vista.frente) + Vector3CrossProduct(anterior_.arriba, vista.arriba) +
                              Vector3CrossProduct(anterior_.derecha, vista.derecha);
        giro = Vector3ClampValue(doble * (0.5f * kDuracionEstela / dt), 0.0f, 0.3f);
        const Vector3 velocidad = (vista.posicion - anterior_.posicion) * (1.0f / dt);
        // 1 = velocidad normal del vuelo libre a esa distancia.
        const float relativa = std::min(Vector3Length(velocidad) / (kImpulso * r), kTurbo);
        avance = Vector3Normalize(velocidad) * (0.045f * relativa);
    }
    const float sigue = 1.0f - std::exp(-10.0f * dt);
    giroEstela_ = Vector3Lerp(giroEstela_, giro, sigue);
    avanceEstela_ = Vector3Lerp(avanceEstela_, avance, sigue);
    anterior_ = vista;
    // En la caída el motor queda al ralentí.
    const float pedido = modo_ == Modo::Libre ? std::clamp(Vector3Length(avance) / (0.045f * kTurbo) * 1.6f, 0.12f, 1.0f) : 0.25f;
    empuje_ += (pedido - empuje_) * (1.0f - std::exp(-6.0f * dt));
    segundos_ = std::fmod(segundos_ + static_cast<double>(dt), 1000.0);
}

void Demo::avanzar(float dt) {
    if (modo_ == Modo::Libre) volar(dt);
    medirEstelas(dt);
    if (pausa_) return;
    double pasa = static_cast<double>(dt) * ritmo() / fisica::kSegundosPorUnidad;
    if (modo_ == Modo::Fisico) {
        // El horizonte no es especial para quien cae: el tiempo restante baja sin interrupción.
        const double final = fisica::tiempoHastaSingularidad(kFinal);
        pasa = std::clamp(pasa, 0.0, std::max(restante_ - final, 0.0));
        restante_ -= pasa;
    }
    // El tiempo propio de quien cae es también el tiempo de Painlevé-Gullstrand.
    // El ruido del disco se repite: se acota para no perder precisión en el shader.
    reloj_ = std::fmod(reloj_ + pasa, 6000.0);
}

void Demo::dibujar() {
    const Calidad& calidad = kCalidades[calidad_];
    const int anchoTotal = GetRenderWidth(), altoTotal = GetRenderHeight();
    const int ancho = std::max(16, static_cast<int>(static_cast<float>(anchoTotal) * calidad.escala));
    const int alto = std::max(16, static_cast<int>(static_cast<float>(altoTotal) * calidad.escala));
    if (escena_.texture.width != ancho || escena_.texture.height != alto) {
        if (escena_.id != 0) UnloadRenderTexture(escena_);
        escena_ = cargarDestino(ancho, alto, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    }
    Vista vista = vistaActual();
    vista.doppler = doppler_ && !cine_;
    vista.giroEstela = giroEstela_;
    vista.avanceEstela = avanceEstela_;
    vista.tiempo = static_cast<float>(reloj_);
    trazador_.dibujar(vista, calidad, escena_);
    posproceso_.preparar(escena_.texture, anchoTotal, altoTotal, cine_);

    BeginDrawing();
    ClearBackground(BLACK);
    posproceso_.componer(escena_.texture, GetScreenWidth(), GetScreenHeight(), cine_);
    dibujarNave(vista);
    if (modo_ == Modo::Fisico) {
        const float fundido = std::clamp((0.065f - static_cast<float>(radio())) / (0.065f - kFinal), 0.0f, 1.0f);
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, fundido));
    }
    dibujarPanel(vista);
    EndDrawing();
}

void Demo::dibujarNave(const Vista& vista) const {
    // La nave va junto a la cámara, en el mismo marco local: su tamaño frente a r_s es
    // despreciable y la luz entre las dos no se curva de forma apreciable.
    Camera3D camara{};
    camara.target = vista.frente;
    camara.up = vista.arriba;
    camara.fovy = vista.campoVertical;
    camara.projection = CAMERA_PERSPECTIVE;
    const Vector3 luz = Vector3Normalize(vista.arriba * 0.75f - vista.derecha * 0.45f - vista.frente * 0.2f);
    BeginMode3D(camara);
    if (modo_ == Modo::Libre) {
        const Vector3 lugar = vista.frente * kDistanciaNave - vista.arriba * kBajadaNave;
        const Vector3 frente = rumboADireccion(rumbo_, altura_);
        const Vector3 derecha{std::cos(rumbo_), 0.0f, std::sin(rumbo_)};
        const Vector3 arriba = Vector3CrossProduct(derecha, frente);
        const Vector3 ala = derecha * std::cos(alabeo_) + arriba * std::sin(alabeo_);
        const Vector3 techo = arriba * std::cos(alabeo_) - derecha * std::sin(alabeo_);
        nave_.dibujar(lugar, ala, techo, Vector3Negate(frente), 1.0f, luz, cine_);
        if (cine_) nave_.dibujarPropulsor(lugar, ala, techo, Vector3Negate(frente), empuje_, static_cast<float>(segundos_));
    } else {
        // Cae con el frente hacia el agujero, y la vista gira a su alrededor.
        const Vista base = mirar(afuera_, 1.0f, 0.0f, 0.0f, false);
        const Vista cerca = mirar(afuera_, 1.0f, mirarAtras_ ? PI : 0.0f, mirarAtras_ ? -asistencia() : asistencia(), false);
        // Efecto visual: la marea real de un agujero tan grande apenas se notaría hasta el final.
        const float final = modo_ == Modo::Quieto ? 0.0f : std::clamp((0.35f - static_cast<float>(radio())) / 0.30f, 0.0f, 1.0f);
        const float estiramiento = 1.0f + 3.5f * final * final;
        const Vector3 lugar = cerca.frente * kDistanciaNave - cerca.arriba * kBajadaNave, atras = Vector3Negate(base.frente);
        nave_.dibujar(lugar, base.derecha, base.arriba, atras, estiramiento, luz, cine_);
        if (cine_) {
            // La boca del motor se aleja con el estiramiento.
            nave_.dibujarPropulsor(lugar + atras * (0.8f * (estiramiento - 1.0f)), base.derecha, base.arriba, atras, empuje_,
                                   static_cast<float>(segundos_));
        }
    }
    EndMode3D();
}

void Demo::texto(const char* contenido, float x, float y, float tamano, Color color) const {
    DrawTextEx(fuente_, contenido, {x, y}, tamano, fuentePropia_ ? 0.0f : tamano / 10.0f, color);
}

void Demo::centrado(const char* contenido, float y, float tamano, Color color) const {
    const Vector2 medida = MeasureTextEx(fuente_, contenido, tamano, fuentePropia_ ? 0.0f : tamano / 10.0f);
    const float x = (static_cast<float>(GetScreenWidth()) - medida.x) / 2.0f;
    DrawRectangleRounded({x - tamano * 0.6f, y - tamano * 0.15f, medida.x + tamano * 1.2f, tamano * 1.3f}, 0.4f, 6, kFondo);
    texto(contenido, x, y, tamano, color);
}

void Demo::dibujarPanel(const Vista& vista) const {
    const float alto = static_cast<float>(GetScreenHeight());
    const float e = std::max(alto / 720.0f, 0.7f);
    const double r = radio();
    const bool dentro = r < 1.0;
    const float ancho = 345.0f * e, izquierda = 16.0f * e;
    const int filas = modo_ == Modo::Fisico ? 7 : modo_ == Modo::Quieto ? 5 : 4;
    const int extra = cine_ && modo_ != Modo::Quieto ? 1 : 0;
    float y = 14.0f * e;
    DrawRectangleRounded({izquierda, y, ancho, (54.0f + 26.0f * static_cast<float>(filas + extra)) * e}, 0.06f, 6, kFondo);
    y += 10.0f * e;
    const char* titulo = modo_ == Modo::Libre ? "Vuelo libre" : modo_ == Modo::Quieto ? "Observador quieto" : "Modo físico: caída libre";
    if (cine_) titulo = modo_ == Modo::Libre ? "Cinematográfico: vuelo" : modo_ == Modo::Quieto ? "Cinematográfico: quieto" : "Cinematográfico: caída";
    texto(titulo, izquierda + 14.0f * e, y, 24.0f * e, kClaro);
    y += 36.0f * e;
    const auto fila = [&](const char* nombre, const std::string& valor) {
        texto(nombre, izquierda + 14.0f * e, y, 19.0f * e, kGris);
        const float largo = MeasureTextEx(fuente_, valor.c_str(), 19.0f * e, fuentePropia_ ? 0.0f : 1.9f * e).x;
        texto(valor.c_str(), izquierda + ancho - 14.0f * e - largo, y, 19.0f * e, kClaro);
        y += 26.0f * e;
    };
    fila("Distancia r/r_s", TextFormat("%.3f", r));
    if (modo_ == Modo::Quieto) {
        const double seno = std::min(1.0, fisica::kParametroCritico / r * std::sqrt(1.0 - 1.0 / r));
        const double sombra = r >= 1.5 ? std::asin(seno) : PI - std::asin(seno);
        fila("Velocidad β", "0");
        fila("Radio de la sombra", TextFormat("%.2f°", sombra * RAD2DEG));
    } else if (modo_ == Modo::Fisico) {
        const double inicio = fisica::tiempoHastaSingularidad(kInicio);
        fila("Velocidad β", TextFormat("%.3f c", fisica::velocidad(r)));
        fila("Tiempo propio τ", tiempo(std::max(inicio - restante_, 0.0) * fisica::kSegundosPorUnidad));
        fila("Hasta la singularidad", tiempo(restante_ * fisica::kSegundosPorUnidad));
        fila("Hasta el horizonte", r > 1.0 ? tiempo((restante_ - 2.0 / 3.0) * fisica::kSegundosPorUnidad) : "cruzado");
    } else {
        fila("Altura sobre el disco", TextFormat("%.2f r_s", static_cast<double>(posicion_.y)));
    }
    if (extra > 0) {
        const double quieto = fisica::quietud(r);
        fila("Observador", quieto >= 1.0 ? "quieto" : quieto > 0.0 ? "de quieto a en caída" : "en caída");
    }
    fila("Ritmo del tiempo", pausa_ ? std::string("en pausa") : std::string(TextFormat("×%.3g", ritmo())));
    fila("Calidad · Doppler", TextFormat("%s · %s", kCalidades[calidad_].nombre, doppler_ && !cine_ ? "sí" : "no"));

    centrado(dentro ? "DENTRO DEL HORIZONTE" : "FUERA", 16.0f * e, 26.0f * e, dentro ? kAviso : kClaro);
    if (modo_ == Modo::Libre && dentro) {
        centrado("Licencia de juego: en la realidad, desde aquí nada puede salir.", 56.0f * e, 19.0f * e, kClaro);
    }

    const float pie = alto - 34.0f * e;
    DrawRectangleRec({0.0f, pie, static_cast<float>(GetScreenWidth()), 34.0f * e}, kFondo);
    const bool terminada = modo_ == Modo::Fisico && r <= static_cast<double>(kFinal) + 1e-4;
    if (modo_ != Modo::Quieto && !terminada) {
        // Si la sombra cubre la vista entera, se dice hacia dónde queda la luz.
        const Vector3 centro = Vector3Negate(Vector3Normalize(vista.posicion));
        const float angulo = std::acos(std::clamp(Vector3DotProduct(vista.frente, centro), -1.0f, 1.0f));
        const float aspecto = static_cast<float>(GetScreenWidth()) / alto;
        const float esquina = std::atan(std::tan(vista.campoVertical * DEG2RAD * 0.5f) * std::sqrt(1.0f + aspecto * aspecto));
        if (static_cast<float>(sombra(r)) > angulo + esquina * 0.9f) {
            centrado("De frente no llega luz. V: mirar hacia atrás", pie - 40.0f * e, 20.0f * e, kAviso);
        }
    }
    const char* ayuda =
        modo_ == Modo::Libre
            ? "Mouse: orientar   W/S/A/D: mover   Shift: turbo   V: atrás   F: caída física   R: reiniciar   T: Doppler   C: cine   1/2/3: calidad   Q: salir"
        : modo_ == Modo::Quieto
            ? "Mouse: mirar   Rueda: distancia   E: volver a caer   F: vuelo libre   V: atrás   T: Doppler   C: cine   1/2/3: calidad   Q: salir"
            : "Mouse: mirar   Espacio: pausa   Flechas: tiempo   F: vuelo libre   V: atrás   R: reiniciar   T: Doppler   C: cine   E: quieto   1/2/3: calidad   Q: salir";
    texto(ayuda, izquierda, alto - 27.0f * e, 16.0f * e, kClaro);
    texto(TextFormat("%d FPS", GetFPS()), static_cast<float>(GetScreenWidth()) - 84.0f * e, 14.0f * e, 20.0f * e, kClaro);

    if (terminada) {
        centrado("Fin de la caída", alto * 0.42f, 44.0f * e, kClaro);
        centrado(TextFormat("Quedaban %s hasta la singularidad.  R: reiniciar   F: vuelo libre",
                            tiempo(restante_ * fisica::kSegundosPorUnidad)),
                 alto * 0.52f, 22.0f * e, kGris);
    }
}

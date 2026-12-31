#include "VistaLejana.h"

#include <algorithm>
#include <cmath>

#include "VistaABordo.h"
#include "raymath.h"
#include "rlgl.h"

namespace {

constexpr float kGrafica = 168.0f;
constexpr float kDistancia = 34.0f;  // de la cámara al agujero, en r_s
constexpr double kTemperatura = 12000.0;  // de la luz de la sonda, en kelvin: azul, para distinguirla del disco
constexpr double kSaturacion = 2.5;
constexpr double kExposicion = 8.0;      // fija: el brillo sigue siendo proporcional a g^4, pero se alcanza a ver el rojo
constexpr double kMasCerca = 1e-6;       // r / r_s - 1 donde acaba la gráfica
constexpr float kPorDecada = 2.2f;       // cuánto se acerca en la escena cada vez que r se divide por 10

// Color de un cuerpo negro, sin brillo (ajuste de T. Helland), en luz lineal.
Vector3 cuerpoNegro(double kelvin) {
    const double t = std::clamp(kelvin, 600.0, 40000.0) / 100.0;
    const double r = t <= 66.0 ? 255.0 : 329.7 * std::pow(t - 60.0, -0.1332);
    const double g = t <= 66.0 ? 99.47 * std::log(t) - 161.1 : 288.1 * std::pow(t - 60.0, -0.0755);
    const double b = t >= 66.0 ? 255.0 : t <= 19.0 ? 0.0 : 138.5 * std::log(t - 10.0) - 305.0;
    const auto lineal = [](double c) { return static_cast<float>(std::pow(std::clamp(c, 0.0, 255.0) / 255.0, 2.2)); };
    return {lineal(r), lineal(g), lineal(b)};
}

// Un cuerpo negro corrido se ve como otro, a la temperatura multiplicada por g.
Color colorVisto(double g, double brillo, float luz = 1.0f) {
    const Vector3 c = cuerpoNegro(kTemperatura * g);
    // Curva suave sobre el canal mayor: lo muy brillante conserva el tono. Este va saturado.
    const float mayor = std::max({c.x, c.y, c.z, 1e-6f});
    const double e = 1.0 - std::exp(-static_cast<double>(mayor * luz) * brillo * kExposicion);
    const auto pantalla = [&](float v) { return static_cast<unsigned char>(255.0 * std::pow(e * std::pow(static_cast<double>(v / mayor), kSaturacion), 1.0 / 2.2)); };
    return {pantalla(c.x), pantalla(c.y), pantalla(c.z), 255};
}

// La sonda de perfil, para comparar colores.
void silueta(Rectangle zona, Color color) {
    const float cuerpo = zona.width * 0.78f, medio = zona.y + zona.height / 2.0f;
    DrawRectangleRec({zona.x, zona.y, cuerpo, zona.height}, color);
    DrawTriangle({zona.x + cuerpo, zona.y}, {zona.x + cuerpo, zona.y + zona.height}, {zona.x + zona.width, medio}, color);
}

// Tubo a lo largo de z, más claro de frente a la cámara.
void tubo(float z0, float z1, float r0, float r1, Vector3 camara, double g, double brillo) {
    constexpr int kLados = 24;
    rlBegin(RL_QUADS);
    for (int i = 0; i < kLados; ++i) {
        const float a = 2.0f * PI * static_cast<float>(i) / kLados, b = 2.0f * PI * static_cast<float>(i + 1) / kLados, m = 0.5f * (a + b);
        const Vector3 n{std::cos(m), std::sin(m), 0.0f};
        const Vector3 mirada = Vector3Normalize(Vector3Subtract(camara, {n.x * r0, n.y * r0, z0}));
        const Color c = colorVisto(g, brillo, 0.25f + 0.75f * std::max(Vector3DotProduct(n, mirada), 0.0f));
        rlColor4ub(c.r, c.g, c.b, 255);
        rlVertex3f(std::cos(a) * r0, std::sin(a) * r0, z0);
        rlVertex3f(std::cos(b) * r0, std::sin(b) * r0, z0);
        rlVertex3f(std::cos(b) * r1, std::sin(b) * r1, z1);
        rlVertex3f(std::cos(a) * r1, std::sin(a) * r1, z1);
    }
    rlEnd();
    // Tapa de atrás, la que mira al observador.
    const Color c = colorVisto(g, brillo, 0.8f);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(c.r, c.g, c.b, 255);
    for (int i = 0; i < kLados; ++i) {
        const float a = 2.0f * PI * static_cast<float>(i) / kLados, b = 2.0f * PI * static_cast<float>(i + 1) / kLados;
        rlVertex3f(0.0f, 0.0f, z0);
        rlVertex3f(std::cos(a) * r0, std::sin(a) * r0, z0);
        rlVertex3f(std::cos(b) * r0, std::sin(b) * r0, z0);
    }
    rlEnd();
}

// En una zona baja no cabe la gráfica.
float altoGrafica(Rectangle zona) { return zona.height < 480.0f ? 0.0f : kGrafica; }

}  // namespace

void VistaLejana::preparar(const Trazador& trazador, const Observador& observador, const Ajustes& ajustes, Rectangle zona) {
    const float alto = zona.height - altoGrafica(zona);
    toma_.ajustar(static_cast<int>(zona.width), static_cast<int>(alto));
    const Vector3 origen = VistaABordo::origen();
    Camera3D camara{};
    const float subida = 12.0f * DEG2RAD, lado = 30.0f * DEG2RAD;
    camara.position = Vector3Scale({std::cos(subida) * std::sin(lado), std::sin(subida), std::cos(subida) * std::cos(lado)}, kDistancia);
    camara.target = Vector3Scale(origen, 1.5f);
    camara.up = {0.0f, 1.0f, 0.0f};
    // En una zona estrecha se abre la vista para que quepa lo mismo.
    camara.fovy = 2.0f * RAD2DEG * std::atan(0.19f * std::max(1.0f, 1.3f * alto / zona.width));
    camara.projection = CAMERA_PERSPECTIVE;

    // El fondo se traza desde esa misma cámara.
    Mirada mirada;
    mirada.posicion = camara.position;
    mirada.frente = Vector3Normalize(Vector3Subtract(camara.target, camara.position));
    mirada.derecha = Vector3Normalize(Vector3CrossProduct(mirada.frente, camara.up));
    mirada.arriba = Vector3CrossProduct(mirada.derecha, mirada.frente);
    mirada.campoVertical = camara.fovy;
    mirada.quieto = true;
    trazador.dibujar(mirada, ajustes, toma_);

    BeginTextureMode(toma_.imagen());
    BeginMode3D(camara);
    rlDisableBackfaceCulling();
    const Vector3 cara = Vector3Normalize(camara.position), z{0.0f, 0.0f, 1.0f};
    DrawCircle3D({0.0f, 0.0f, 0.0f}, 1.0f, Vector3Normalize(Vector3CrossProduct(z, cara)), std::acos(cara.z) * RAD2DEG, Fade(espacio::kHorizonte, 0.8f));
    rlDrawRenderBatchActive();
    // Se dibuja a lo largo de z y se gira hacia su dirección de caída.
    const Quaternion giro = QuaternionFromVector3ToVector3(z, origen);
    const Vector3 ojo = Vector3RotateByQuaternion(camara.position, QuaternionInvert(giro));
    rlPushMatrix();
    rlMultMatrixf(MatrixToFloat(QuaternionToMatrix(giro)));

    const Sonda& sonda = observador.vista();
    const double g = observador.g(), brillo = observador.brillo();
    // Metros a unidades de la escena; al alargarse se comprime para que quepa.
    const float escala = 0.8f * static_cast<float>(std::sqrt(Sonda::kLongitud / sonda.extension()));
    const float medio = 0.5f * static_cast<float>(sonda.extension()) * escala;
    const float centro = 1.0f + kPorDecada * static_cast<float>(std::log10(1.0 + observador.altura())) + medio;
    sonda_ = GetWorldToScreenEx(Vector3Scale(origen, centro), camara, toma_.imagen().texture.width, toma_.imagen().texture.height);
    const double porSegmento = Sonda::kLongitud / Sonda::kSegmentos;
    const auto radio = [](int indice) { return 0.5f * static_cast<float>(Sonda::kAncho) * std::sqrt(Clamp(static_cast<float>(Sonda::kSegmentos - indice) / 7.0f, 0.03f, 1.0f)); };
    for (const Sonda::Trozo& t : sonda.trozos()) {
        for (int i = 0; i < t.cantidad; ++i) {
            const double x = t.x + (static_cast<double>(i) + 0.5 - 0.5 * t.cantidad) * porSegmento, mitad = 0.5 * porSegmento * t.largo;
            const float ancho0 = std::max(radio(t.primero + i) * static_cast<float>(t.ancho) * escala, 0.070f);
            const float ancho1 = std::max(radio(t.primero + i + 1) * static_cast<float>(t.ancho) * escala, 0.070f);
            tubo(centro - static_cast<float>(x - mitad) * escala, centro - static_cast<float>(x + mitad) * escala, ancho0, ancho1, ojo, g, brillo);
        }
    }
    rlPopMatrix();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    EndMode3D();
    EndTextureMode();
}

void VistaLejana::dibujar(const Interfaz& interfaz, const Observador& observador, const Ajustes& ajustes, Rectangle zona) const {
    const float grafica = altoGrafica(zona), alto = zona.height - grafica, ancho = zona.width - 48.0f;
    toma_.pintar(zona.x, zona.y);
    DrawRectangleRec({zona.x, zona.y, zona.width, 78.0f}, Fade(BLACK, 0.55f));
    // Entre tanta luz, y al apagarse, hace falta decir dónde está.
    const bool apagada = observador.brillo() < 1e-5;
    const Vector2 aqui{zona.x + sonda_.x, zona.y + sonda_.y}, rotulo{aqui.x - 64.0f, aqui.y + 6.0f};
    const char* nombre = apagada ? "Sonda, apagada" : "Sonda";
    const float largo = interfaz.ancho(nombre, 16.0f);
    DrawLineEx({rotulo.x, rotulo.y + 9.0f}, {aqui.x - 14.0f, aqui.y + 2.0f}, 1.5f, espacio::kSonda);
    DrawRectangleRounded({rotulo.x - largo - 12.0f, rotulo.y - 2.0f, largo + 12.0f, 22.0f}, 0.3f, 4, Fade(BLACK, 0.6f));
    interfaz.texto(nombre, rotulo.x - largo - 6.0f, rotulo.y, 16.0f, espacio::kSonda);
    interfaz.ajustado("Observador lejano, quieto. Ve la luz que salió de la sonda hace tiempo.", zona.x + 24.0f, zona.y + 12.0f, 16.0f, ancho, espacio::kTexto);
    interfaz.ajustado(std::string("Escala exagerada: sonda ampliada, muy expuesta y saturada; distancias comprimidas") + (ajustes.disco ? ", giro del disco frenado." : "."), zona.x + 24.0f, zona.y + 33.0f, 16.0f, ancho, espacio::kAviso);
    interfaz.ajustado(ajustes.lente > 0.5f ? "Círculo verde: tamaño real del horizonte. La lente agranda la sombra 2,6 veces." : "Círculo verde: horizonte. Sin lente se ve de su tamaño.", zona.x + 24.0f, zona.y + 54.0f, 16.0f, ancho, espacio::kHorizonte);

    // El color con que sale y el que llega, sobre gris para que se note también el negro.
    const Rectangle caja{zona.x + 14.0f, zona.y + alto - 76.0f, 226.0f, 64.0f};
    DrawRectangleRounded(caja, 0.14f, 6, {92, 102, 124, 255});
    interfaz.texto("Así sale", caja.x + 12.0f, caja.y + 9.0f, 16.0f, espacio::kTexto);
    interfaz.texto("Así llega", caja.x + 12.0f, caja.y + 36.0f, 16.0f, espacio::kTexto);
    silueta({caja.x + 96.0f, caja.y + 9.0f, 116.0f, 18.0f}, colorVisto(1.0, 1.0));
    silueta({caja.x + 96.0f, caja.y + 37.0f, 116.0f, 18.0f}, colorVisto(observador.g(), observador.brillo()));
    if (apagada) {
        const float aviso = zona.y + std::min(alto * 0.78f, alto - 110.0f);
        DrawRectangleRec({zona.x + zona.width / 2.0f - 160.0f, aviso - 4.0f, 320.0f, 30.0f}, Fade(BLACK, 0.6f));
        interfaz.centrado("Se apagó. Nunca se la ve cruzar.", zona.x + zona.width / 2.0f, aviso, 20.0f, espacio::kPeligro);
    }
    if (grafica > 0.0f) dibujarGrafica(interfaz, observador, {zona.x, zona.y + alto, zona.width, kGrafica});
}

void VistaLejana::dibujarGrafica(const Interfaz& interfaz, const Observador& observador, Rectangle zona) const {
    DrawRectangleRec(zona, colores::kFondo);
    DrawLineEx({zona.x, zona.y}, {zona.x + zona.width, zona.y}, 1.0f, colores::kLinea);
    const fisica::Agujero& a = observador.vista().agujero();
    const double lejos = observador.vista().inicio() / a.radio() - 1.0;
    const float izquierda = zona.x + 40.0f, derecha = zona.x + zona.width - 40.0f, base = zona.y + 124.0f, alto = 84.0f;
    const auto en = [&](double altura) {
        const double t = std::log(lejos / altura) / std::log(lejos / kMasCerca);
        return izquierda + (derecha - izquierda) * static_cast<float>(std::clamp(t, 0.0, 1.0));
    };
    interfaz.texto("g", zona.x + 24.0f, zona.y + 8.0f, 16.0f, colores::kAviso);
    interfaz.texto("y brillo g⁴", zona.x + 38.0f, zona.y + 8.0f, 16.0f, colores::kPeligro);
    interfaz.ajustado("de 0 a 1, al acercarse al horizonte", zona.x + 126.0f, zona.y + 8.0f, 16.0f, zona.width - 150.0f, colores::kTenue);
    DrawLineEx({izquierda, base}, {derecha, base}, 2.0f, colores::kEje);
    DrawLineEx({izquierda, base - alto}, {derecha, base - alto}, 1.0f, colores::kLinea);
    constexpr int kPuntos = 160;
    Vector2 antes[2]{};
    for (int i = 0; i <= kPuntos; ++i) {
        const double altura = lejos * std::pow(kMasCerca / lejos, static_cast<double>(i) / kPuntos);
        // 1 - 1/sqrt(1 + h), sin perder cifras cuando h es minúscula.
        const double raiz = std::sqrt(1.0 + altura), g = altura / (raiz * (1.0 + raiz));
        const Vector2 ahora[2]{{en(altura), base - alto * static_cast<float>(g)}, {en(altura), base - alto * static_cast<float>(g * g * g * g)}};
        if (i > 0) {
            DrawLineEx(antes[0], ahora[0], 2.0f, colores::kAviso);
            DrawLineEx(antes[1], ahora[1], 2.0f, colores::kPeligro);
        }
        antes[0] = ahora[0];
        antes[1] = ahora[1];
    }
    for (int e = 2; e >= -6; e -= 2) {
        const double altura = std::pow(10.0, e);
        if (altura > lejos) continue;
        DrawLineEx({en(altura), base - 4.0f}, {en(altura), base + 4.0f}, 2.0f, colores::kEje);
        interfaz.centrado(e == 2 ? "100" : e == 0 ? "1" : e == -2 ? "0,01" : (e == -4 ? "0,0001" : "0,000001"), en(altura), base + 6.0f, 14.0f, colores::kTenue);
    }
    interfaz.ajustado("Distancia al horizonte, en r_s: por mucho que espere, nunca es cero", izquierda, base + 23.0f, 15.0f, derecha - izquierda, colores::kTenue);
    const float x = en(observador.altura());
    DrawLineEx({x, base - alto - 6.0f}, {x, base}, 2.0f, colores::kSonda);
    DrawCircleV({x, base - alto * static_cast<float>(observador.g())}, 5.0f, colores::kAviso);
    DrawCircleV({x, base - alto * static_cast<float>(observador.brillo())}, 5.0f, colores::kPeligro);
}

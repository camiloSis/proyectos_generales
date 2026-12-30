#pragma once

#include "Nave.h"
#include "Posproceso.h"
#include "Trazador.h"

// Tiempo, controles, nave y panel.
class Demo {
public:
    // Físico: caída automática. Libre: la nave se pilota y puede cruzar el horizonte en los
    // dos sentidos. Quieto: observador a distancia fija, para validar.
    enum class Modo { Fisico, Libre, Quieto };

    static constexpr float kInicio = 20.0f;  // en r_s
    static constexpr float kFinal = 0.05f;
    static constexpr Vector3 kSalida{0.0f, 0.2084599f, 0.9780309f};  // 12 grados sobre el disco

    explicit Demo(const Trazador& trazador);
    ~Demo();
    Demo(const Demo&) = delete;
    Demo& operator=(const Demo&) = delete;

    bool ejecutar();  // false si faltan shaders

    // Observador en afuera * r. giro y cabeceo, en radianes, se miden desde el centro del agujero.
    // Cambia una vista al modo cinematográfico: sin Doppler y con observador quieto lejos.
    static void aplicarCine(Vista& vista);
    static Vista mirar(Vector3 afuera, float r, float giro, float cabeceo, bool estatico);

private:
    void leerControles(float dt);
    void avanzar(float dt);
    void volar(float dt);
    void reiniciar();
    void medirEstelas(float dt);
    void cambiarVuelo();
    void apuntarAlCentro();
    void dibujar();
    void dibujarNave(const Vista& vista) const;
    void dibujarPanel(const Vista& vista) const;
    void texto(const char* contenido, float x, float y, float tamano, Color color) const;
    void centrado(const char* contenido, float y, float tamano, Color color) const;
    Vista vistaActual() const;
    float campo(float r) const;
    double sombra(double r) const;
    double radio() const;
    double ritmo() const;       // segundos de la nave por segundo real
    float asistencia() const;   // cabeceo que mantiene a la vista el borde de la sombra

    const Trazador& trazador_;
    Posproceso posproceso_;
    Nave nave_;
    Font fuente_{};
    bool fuentePropia_ = false;
    RenderTexture2D escena_{};

    Modo modo_ = Modo::Fisico;
    Vector3 afuera_ = kSalida;  // dirección desde el centro, en los modos físico y quieto
    double restante_ = 0.0;     // tiempo propio hasta la singularidad, en r_s/c
    double reloj_ = 0.0;        // tiempo que mueve el disco, en r_s/c
    double rapidez_ = 1.0;
    float radioQuieto_ = 8.0f;
    float giro_ = 0.0f;
    float cabeceo_ = 0.0f;
    int calidad_ = 0;
    bool pausa_ = false;
    bool doppler_ = true;
    bool raton_ = true;
    bool mirarAtras_ = false;

    // Modo cinematográfico: solo cambia la imagen, no el movimiento.
    bool cine_ = false;
    Vista anterior_{};
    Vector3 giroEstela_{}, avanceEstela_{};  // suavizados
    float empuje_ = 0.0f;
    double segundos_ = 0.0;

    // Vuelo libre. Rumbo y altura respecto al plano del disco; la cámara los sigue.
    Vector3 posicion_{};
    Vector3 velocidad_{};
    float rumbo_ = 0.0f, altura_ = 0.0f;
    float rumboCamara_ = 0.0f, alturaCamara_ = 0.0f;
    float alabeo_ = 0.0f;
};

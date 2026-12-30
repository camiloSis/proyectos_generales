#include "Trazador.h"

#include <cmath>

#include "Fisica.h"
#include "raymath.h"
#include "rlgl.h"

namespace {

constexpr int kRanuraCielo = 6;  // unidad de textura que raylib no usa

}  // namespace

Trazador::Trazador() : shader_(cargarShader("agujero_negro")) {}

Trazador::~Trazador() {
    if (shader_.id != 0) UnloadShader(shader_);
}

void Trazador::entero(const char* nombre, int valor) const {
    SetShaderValue(shader_, GetShaderLocation(shader_, nombre), &valor, SHADER_UNIFORM_INT);
}

void Trazador::real(const char* nombre, float valor) const {
    SetShaderValue(shader_, GetShaderLocation(shader_, nombre), &valor, SHADER_UNIFORM_FLOAT);
}

void Trazador::vector(const char* nombre, Vector3 valor) const {
    SetShaderValue(shader_, GetShaderLocation(shader_, nombre), &valor, SHADER_UNIFORM_VEC3);
}

void Trazador::dibujar(const Vista& vista, const Calidad& calidad, const RenderTexture2D& destino,
                       Salida salida) const {
    const float ancho = static_cast<float>(destino.texture.width);
    const float alto = static_cast<float>(destino.texture.height);
    const float tangente = std::tan(vista.campoVertical * DEG2RAD * 0.5f);
    const Vector2 medio{tangente * ancho / alto, tangente};
    const Vector2 tamano{ancho, alto};
    SetShaderValue(shader_, GetShaderLocation(shader_, "medioCampo"), &medio, SHADER_UNIFORM_VEC2);
    SetShaderValue(shader_, GetShaderLocation(shader_, "tamano"), &tamano, SHADER_UNIFORM_VEC2);
    vector("camPos", vista.posicion);
    vector("camDerecha", vista.derecha);
    vector("camArriba", vista.arriba);
    vector("camFrente", vista.frente);
    entero("estatico", vista.estatico ? 1 : 0);
    entero("disco", vista.disco ? 1 : 0);
    entero("doppler", vista.doppler ? 1 : 0);
    entero("cine", vista.cine ? 1 : 0);
    real("quietud", vista.quietud);
    const double r = static_cast<double>(Vector3Length(vista.posicion));
    real("sombra", static_cast<float>(fisica::sombraObservador(r, vista.estatico ? 1.0 : static_cast<double>(vista.quietud))));
    vector("giroEstela", vista.giroEstela);
    vector("avanceEstela", vista.avanceEstela);
    real("tiempo", vista.tiempo);
    entero("cielo", kRanuraCielo);
    entero("salida", static_cast<int>(salida));
    entero("pasosMaximos", calidad.pasos);
    real("giroMaximo", calidad.giro);

    rlActiveTextureSlot(kRanuraCielo);
    rlEnableTextureCubemap(cielo_.textura());
    rlActiveTextureSlot(0);
    pasada(destino, shader_);
}

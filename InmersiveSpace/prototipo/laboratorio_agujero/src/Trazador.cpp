#include "Trazador.h"

#include <algorithm>
#include <cmath>

#include "rlgl.h"

namespace {

constexpr int kRanuraCielo = 6;  // unidad de textura que raylib no usa
constexpr float kEscala = 0.6f;  // de la resolución de la ventana
constexpr float kExposicion = 0.6f;

void entero(Shader s, const char* nombre, int valor) { SetShaderValue(s, GetShaderLocation(s, nombre), &valor, SHADER_UNIFORM_INT); }
void real(Shader s, const char* nombre, float valor) { SetShaderValue(s, GetShaderLocation(s, nombre), &valor, SHADER_UNIFORM_FLOAT); }
void vector(Shader s, const char* nombre, Vector2 valor) { SetShaderValue(s, GetShaderLocation(s, nombre), &valor, SHADER_UNIFORM_VEC2); }
void vector(Shader s, const char* nombre, Vector3 valor) { SetShaderValue(s, GetShaderLocation(s, nombre), &valor, SHADER_UNIFORM_VEC3); }

}  // namespace

Toma::~Toma() {
    liberar();
}

void Toma::liberar() {
    if (imagen_.id == 0) return;
    for (const RenderTexture2D& t : {escena_, cercano_[0], cercano_[1], lejano_[0], lejano_[1], imagen_}) UnloadRenderTexture(t);
    imagen_ = {};
}

void Toma::ajustar(int ancho, int alto) {
    ancho = std::max(ancho, 16);
    alto = std::max(alto, 16);
    if (imagen_.id != 0 && imagen_.texture.width == ancho && imagen_.texture.height == alto) return;
    liberar();
    const auto hdr = [&](float escala) {
        return cargarDestino(std::max(static_cast<int>(static_cast<float>(ancho) * escala), 1), std::max(static_cast<int>(static_cast<float>(alto) * escala), 1),
                             PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    };
    escena_ = hdr(kEscala);
    for (RenderTexture2D& t : cercano_) t = hdr(0.25f);
    for (RenderTexture2D& t : lejano_) t = hdr(0.0625f);
    imagen_ = LoadRenderTexture(ancho, alto);
    SetTextureFilter(imagen_.texture, TEXTURE_FILTER_BILINEAR);
}

void Toma::pintar(float x, float y) const {
    const float ancho = static_cast<float>(imagen_.texture.width), alto = static_cast<float>(imagen_.texture.height);
    DrawTextureRec(imagen_.texture, {0.0f, 0.0f, ancho, -alto}, {x, y}, WHITE);
}

Trazador::Trazador()
    : agujero_(cargarShader("agujero_negro")), brillo_(cargarShader("brillo")), desenfoque_(cargarShader("desenfoque")), composicion_(cargarShader("composicion")) {}

Trazador::~Trazador() {
    for (const Shader& s : {agujero_, brillo_, desenfoque_, composicion_}) {
        if (s.id != 0) UnloadShader(s);
    }
}

bool Trazador::listo() const {
    return agujero_.id != 0 && brillo_.id != 0 && desenfoque_.id != 0 && composicion_.id != 0 && cielo_.textura() != 0;
}

void Trazador::trazar(const Mirada& mirada, const Ajustes& ajustes, const RenderTexture2D& destino, int salida, int pasos, float giro) const {
    const Vector2 tamano{static_cast<float>(destino.texture.width), static_cast<float>(destino.texture.height)};
    const float tangente = std::tan(mirada.campoVertical * DEG2RAD * 0.5f);
    vector(agujero_, "tamano", tamano);
    vector(agujero_, "medioCampo", Vector2{tangente * tamano.x / tamano.y, tangente});
    vector(agujero_, "camPos", mirada.posicion);
    vector(agujero_, "camDerecha", mirada.derecha);
    vector(agujero_, "camArriba", mirada.arriba);
    vector(agujero_, "camFrente", mirada.frente);
    entero(agujero_, "estatico", mirada.quieto ? 1 : 0);
    entero(agujero_, "disco", ajustes.disco ? 1 : 0);
    real(agujero_, "lente", ajustes.lente);
    real(agujero_, "tiempo", ajustes.tiempo);
    entero(agujero_, "salida", salida);
    entero(agujero_, "pasosMaximos", pasos);
    real(agujero_, "giroMaximo", giro);
    entero(agujero_, "cielo", kRanuraCielo);
    rlActiveTextureSlot(kRanuraCielo);
    rlEnableTextureCubemap(cielo_.textura());
    rlActiveTextureSlot(0);
    pasada(destino, agujero_);
}

void Trazador::direcciones(const Mirada& mirada, const Ajustes& ajustes, const RenderTexture2D& destino) const {
    trazar(mirada, ajustes, destino, 1, 360, 0.10f);
}

void Trazador::desenfocar(const RenderTexture2D* par, int veces) const {
    for (int i = 0; i < veces; ++i) {
        vector(desenfoque_, "paso", Vector2{1.0f / static_cast<float>(par[0].texture.width), 0.0f});
        pasada(par[1], desenfoque_, &par[0].texture);
        vector(desenfoque_, "paso", Vector2{0.0f, 1.0f / static_cast<float>(par[0].texture.height)});
        pasada(par[0], desenfoque_, &par[1].texture);
    }
}

void Trazador::dibujar(const Mirada& mirada, const Ajustes& ajustes, Toma& toma) const {
    trazar(mirada, ajustes, toma.escena_, 0, 180, 0.18f);
    const Texture2D& escena = toma.escena_.texture;
    vector(brillo_, "paso", Vector2{1.0f / static_cast<float>(escena.width), 1.0f / static_cast<float>(escena.height)});
    real(brillo_, "exposicion", kExposicion);
    real(brillo_, "umbral", 1.1f);
    real(brillo_, "maximo", 16.0f);
    pasada(toma.cercano_[0], brillo_, &escena);
    desenfocar(toma.cercano_, 1);
    vector(desenfoque_, "paso", Vector2{0.5f / static_cast<float>(toma.lejano_[0].texture.width), 0.0f});
    pasada(toma.lejano_[0], desenfoque_, &toma.cercano_[0].texture);
    desenfocar(toma.lejano_, 2);

    real(composicion_, "exposicion", kExposicion);
    const float ancho = static_cast<float>(toma.imagen_.texture.width), alto = static_cast<float>(toma.imagen_.texture.height);
    BeginTextureMode(toma.imagen_);
    ClearBackground(BLACK);
    BeginShaderMode(composicion_);
    SetShaderValueTexture(composicion_, GetShaderLocation(composicion_, "cercano"), toma.cercano_[0].texture);
    SetShaderValueTexture(composicion_, GetShaderLocation(composicion_, "lejano"), toma.lejano_[0].texture);
    DrawTexturePro(escena, {0.0f, 0.0f, static_cast<float>(escena.width), -static_cast<float>(escena.height)}, {0.0f, 0.0f, ancho, alto}, {0.0f, 0.0f}, 0.0f, WHITE);
    EndShaderMode();
    EndTextureMode();
}

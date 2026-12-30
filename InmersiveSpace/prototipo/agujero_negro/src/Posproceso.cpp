#include "Posproceso.h"

#include <algorithm>

#include "Recursos.h"

namespace {

constexpr float kExposicion = 0.6f;
constexpr float kExposicionCine = 0.95f;

void vector2(Shader shader, const char* nombre, Vector2 valor) {
    SetShaderValue(shader, GetShaderLocation(shader, nombre), &valor, SHADER_UNIFORM_VEC2);
}

void real(Shader shader, const char* nombre, float valor) {
    SetShaderValue(shader, GetShaderLocation(shader, nombre), &valor, SHADER_UNIFORM_FLOAT);
}

Vector2 pixelDe(const Texture2D& textura) {
    return {1.0f / static_cast<float>(textura.width), 1.0f / static_cast<float>(textura.height)};
}

}  // namespace

Posproceso::Posproceso()
    : brillo_(cargarShader("brillo")),
      desenfoque_(cargarShader("desenfoque")),
      composicion_(cargarShader("composicion")),
      reducir_(cargarShader("reducir")),
      ampliar_(cargarShader("ampliar")) {
    listo_ = brillo_.id != 0 && desenfoque_.id != 0 && composicion_.id != 0 && reducir_.id != 0 && ampliar_.id != 0;
}

Posproceso::~Posproceso() {
    liberar();
    for (const Shader& shader : {brillo_, desenfoque_, composicion_, reducir_, ampliar_}) {
        if (shader.id != 0) UnloadShader(shader);
    }
}

void Posproceso::liberar() {
    if (ancho_ == 0) return;
    for (const RenderTexture2D& destino : {cercano_[0], cercano_[1], lejano_[0], lejano_[1]}) UnloadRenderTexture(destino);
    for (const RenderTexture2D& destino : baja_) UnloadRenderTexture(destino);
    for (const RenderTexture2D& destino : sube_) UnloadRenderTexture(destino);
    ancho_ = 0;
}

void Posproceso::desenfocar(RenderTexture2D* par, int veces) const {
    const float x = 1.0f / static_cast<float>(par[0].texture.width), y = 1.0f / static_cast<float>(par[0].texture.height);
    for (int i = 0; i < veces; ++i) {
        vector2(desenfoque_, "paso", {x, 0.0f});
        pasada(par[1], desenfoque_, &par[0].texture);
        vector2(desenfoque_, "paso", {0.0f, y});
        pasada(par[0], desenfoque_, &par[1].texture);
    }
}

void Posproceso::crear(int ancho, int alto) {
    liberar();
    ancho_ = ancho;
    alto_ = alto;
    const auto fraccion = [&](int divisor) {
        return cargarDestino(std::max(ancho / divisor, 1), std::max(alto / divisor, 1), PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    };
    for (int i = 0; i < 2; ++i) {
        cercano_[i] = fraccion(4);
        lejano_[i] = fraccion(16);
    }
    for (int i = 0; i < kNiveles; ++i) baja_[i] = fraccion(2 << i);
    for (int i = 0; i + 1 < kNiveles; ++i) sube_[i] = fraccion(2 << i);
}

void Posproceso::resplandorCine(const Texture2D& escena) {
    pasada(baja_[0], brillo_, &escena);
    for (int i = 1; i < kNiveles; ++i) {
        vector2(reducir_, "paso", pixelDe(baja_[i - 1].texture));
        pasada(baja_[i], reducir_, &baja_[i - 1].texture);
    }
    // De vuelta hacia arriba, cada nivel suma su halo: el resultado tiene núcleo y velo.
    real(ampliar_, "reparto", 0.70f);
    for (int i = kNiveles - 2; i >= 0; --i) {
        const Texture2D& menor = i == kNiveles - 2 ? baja_[i + 1].texture : sube_[i + 1].texture;
        vector2(ampliar_, "paso", pixelDe(menor));
        pasada(sube_[i], ampliar_, &menor, &baja_[i].texture, "mayor");
    }
}

void Posproceso::preparar(const Texture2D& escena, int ancho, int alto, bool cine) {
    if (ancho != ancho_ || alto != alto_) crear(ancho, alto);
    vector2(brillo_, "paso", pixelDe(escena));
    real(brillo_, "exposicion", cine ? kExposicionCine : kExposicion);
    real(brillo_, "umbral", cine ? 0.7f : 1.1f);
    real(brillo_, "maximo", cine ? 24.0f : 16.0f);
    if (cine) {
        resplandorCine(escena);
        return;
    }
    pasada(cercano_[0], brillo_, &escena);
    desenfocar(cercano_, 1);
    // El primer pase reduce el tamaño: se lee con pasos del ancho del destino.
    vector2(desenfoque_, "paso", {0.5f / static_cast<float>(lejano_[0].texture.width), 0.0f});
    pasada(lejano_[0], desenfoque_, &cercano_[0].texture);
    desenfocar(lejano_, 2);
}

void Posproceso::componer(const Texture2D& escena, int ancho, int alto, bool cine) const {
    const int modo = cine ? 1 : 0;
    SetShaderValue(composicion_, GetShaderLocation(composicion_, "cine"), &modo, SHADER_UNIFORM_INT);
    real(composicion_, "exposicion", cine ? kExposicionCine : kExposicion);
    BeginShaderMode(composicion_);
    SetShaderValueTexture(composicion_, GetShaderLocation(composicion_, "cercano"), cine ? sube_[0].texture : cercano_[0].texture);
    SetShaderValueTexture(composicion_, GetShaderLocation(composicion_, "lejano"), lejano_[0].texture);
    const Rectangle origen{0.0f, 0.0f, static_cast<float>(escena.width), -static_cast<float>(escena.height)};
    DrawTexturePro(escena, origen, {0.0f, 0.0f, static_cast<float>(ancho), static_cast<float>(alto)}, {0.0f, 0.0f}, 0.0f, WHITE);
    EndShaderMode();
}

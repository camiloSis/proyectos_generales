#include "Recursos.h"

#include <cstring>
#include <string>
#include <vector>

#include "rlgl.h"

Shader cargarShader(const char* nombre) {
    const std::string archivo = std::string(GetApplicationDirectory()) + "shaders/" + nombre + ".fs";
    Shader shader = LoadShader(nullptr, archivo.c_str());
    // Si el shader falla, raylib devuelve el básico.
    if (shader.id == rlGetShaderIdDefault()) {
        TraceLog(LOG_WARNING, "No se pudo cargar %s", archivo.c_str());
        shader = {};
    }
    return shader;
}

RenderTexture2D cargarDestino(int ancho, int alto, int formato) {
    RenderTexture2D destino{};
    destino.id = rlLoadFramebuffer();
    destino.texture = {rlLoadTexture(nullptr, ancho, alto, formato, 1), ancho, alto, 1, formato};
    rlFramebufferAttach(destino.id, destino.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    SetTextureFilter(destino.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(destino.texture, TEXTURE_WRAP_CLAMP);
    return destino;
}

void pasada(const RenderTexture2D& destino, Shader shader, const Texture2D* fuente, const Texture2D* segunda,
            const char* nombreSegunda) {
    const float ancho = static_cast<float>(destino.texture.width), alto = static_cast<float>(destino.texture.height);
    BeginTextureMode(destino);
    rlDisableColorBlend();  // el canal alfa puede llevar datos
    BeginShaderMode(shader);
    if (segunda != nullptr) SetShaderValueTexture(shader, GetShaderLocation(shader, nombreSegunda), *segunda);
    if (fuente != nullptr) {
        // La altura negativa compensa que OpenGL guarda las filas al revés.
        const Rectangle origen{0.0f, 0.0f, static_cast<float>(fuente->width), -static_cast<float>(fuente->height)};
        DrawTexturePro(*fuente, origen, {0.0f, 0.0f, ancho, alto}, {0.0f, 0.0f}, 0.0f, WHITE);
    } else {
        DrawRectangleRec({0.0f, 0.0f, ancho, alto}, WHITE);
    }
    EndShaderMode();
    rlEnableColorBlend();
    EndTextureMode();
}

Cielo::Cielo() {
    const Shader shader = cargarShader("cielo");
    if (shader.id == 0) return;
    constexpr int kFormato = PIXELFORMAT_UNCOMPRESSED_R16G16B16A16;
    constexpr std::size_t kPixel = 8;  // bytes

    // rlLoadTextureCubemap espera los datos por nivel y, dentro de cada uno, por cara.
    std::vector<std::size_t> inicio;
    std::size_t total = 0;
    for (int lado = kLado; lado >= 1; lado /= 2) {
        inicio.push_back(total);
        total += 6 * kPixel * static_cast<std::size_t>(lado) * static_cast<std::size_t>(lado);
    }
    const int niveles = static_cast<int>(inicio.size());
    std::vector<unsigned char> datos(total);
    std::vector<RenderTexture2D> cadena;
    for (int lado = kLado; lado >= 1; lado /= 2) cadena.push_back(cargarDestino(lado, lado, kFormato));

    const auto entero = [&](const char* nombre, int valor) {
        SetShaderValue(shader, GetShaderLocation(shader, nombre), &valor, SHADER_UNIFORM_INT);
    };
    const float lado0 = static_cast<float>(kLado);
    SetShaderValue(shader, GetShaderLocation(shader, "lado"), &lado0, SHADER_UNIFORM_FLOAT);
    // En los niveles menores, "anterior" es la textura que se dibuja (texture0).
    entero("anterior", 0);
    for (int cara = 0; cara < 6; ++cara) {
        entero("cara", cara);
        for (int nivel = 0; nivel < niveles; ++nivel) {
            const RenderTexture2D& destino = cadena[static_cast<std::size_t>(nivel)];
            entero("nivel", nivel);
            pasada(destino, shader, nivel > 0 ? &cadena[static_cast<std::size_t>(nivel - 1)].texture : nullptr);
            const int lado = destino.texture.width;
            const std::size_t bytes = kPixel * static_cast<std::size_t>(lado) * static_cast<std::size_t>(lado);
            void* pixeles = rlReadTexturePixels(destino.texture.id, lado, lado, kFormato);
            if (pixeles == nullptr) continue;
            std::memcpy(datos.data() + inicio[static_cast<std::size_t>(nivel)] + static_cast<std::size_t>(cara) * bytes, pixeles, bytes);
            MemFree(pixeles);
        }
    }
    textura_ = rlLoadTextureCubemap(datos.data(), kLado, kFormato, niveles);
    for (const RenderTexture2D& destino : cadena) UnloadRenderTexture(destino);
    UnloadShader(shader);
}

Cielo::~Cielo() {
    if (textura_ != 0) rlUnloadTexture(textura_);
}

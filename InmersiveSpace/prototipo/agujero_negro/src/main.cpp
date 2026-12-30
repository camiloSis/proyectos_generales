#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "Demo.h"
#include "Posproceso.h"
#include "Trazador.h"
#include "Validacion.h"

namespace {

int capturar(const Trazador& trazador, int argc, char** argv) {
    // --captura archivo.png r giro cabeceo estatico doppler cine
    const auto numero = [&](int i, float defecto) { return argc > i ? static_cast<float>(std::atof(argv[i])) : defecto; };
    const RenderTexture2D escena = cargarDestino(1280, 720, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    const RenderTexture2D destino = LoadRenderTexture(1280, 720);
    Vista vista = Demo::mirar(Demo::kSalida, numero(3, Demo::kInicio), numero(4, 0.0f) * DEG2RAD, numero(5, 0.0f) * DEG2RAD,
                              numero(6, 0.0f) > 0.5f);
    vista.doppler = numero(7, 1.0f) > 0.5f;
    const bool cine = numero(8, 0.0f) > 0.5f;
    if (cine) Demo::aplicarCine(vista);
    Posproceso posproceso;
    if (!posproceso.listo()) return 1;
    trazador.dibujar(vista, kCalidades[2], escena);
    posproceso.preparar(escena.texture, 1280, 720, cine);
    BeginTextureMode(destino);
    posproceso.componer(escena.texture, 1280, 720, cine);
    EndTextureMode();
    Image imagen = LoadImageFromTexture(destino.texture);
    ImageFlipVertical(&imagen);
    const bool bien = ExportImage(imagen, argv[2]);
    UnloadImage(imagen);
    UnloadRenderTexture(destino);
    UnloadRenderTexture(escena);
    return bien ? 0 : 1;
}

int ejecutar(int argc, char** argv) {
    const Trazador trazador;
    if (!trazador.listo()) {
        std::fprintf(stderr, "No se pudo preparar el shader o el cielo\n");
        return 1;
    }
    if (argc > 1 && std::strcmp(argv[1], "--validar") == 0) return validar(trazador) == 0 ? 0 : 1;
    if (argc > 2 && std::strcmp(argv[1], "--captura") == 0) return capturar(trazador, argc, argv);
    return Demo(trazador).ejecutar() ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(argc > 1 ? FLAG_WINDOW_HIDDEN : FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Agujero negro de Schwarzschild");
    const int codigo = ejecutar(argc, argv);
    CloseWindow();
    return codigo;
}

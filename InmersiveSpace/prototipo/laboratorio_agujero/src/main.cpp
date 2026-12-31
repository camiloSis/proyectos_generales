#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "Laboratorio.h"
#include "Validacion.h"
#include "raylib.h"

namespace {

// --captura archivo.png masa umbral r_en_km [vista: 0 menú, 1 a bordo, 2 lejana, 3 lateral, 4 dividida] [lente 0/1] [disco 0/1]
int capturar(const Trazador& trazador, int argc, char** argv) {
    const auto opcion = [&](int i, int defecto) { return argc > i ? std::atoi(argv[i]) : defecto; };
    Laboratorio laboratorio(trazador);
    laboratorio.preparar(std::atof(argv[3]), std::atof(argv[4]), std::atof(argv[5]) * 1000.0,
                         static_cast<Vista>(std::clamp(opcion(6, 4), 1, static_cast<int>(Vista::Total)) - 1), opcion(7, 1) != 0, opcion(8, 1) != 0);
    if (opcion(6, 4) == 0) laboratorio.abrirMenu();
    laboratorio.dibujarEscenas();
    const RenderTexture2D destino = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());
    BeginTextureMode(destino);
    laboratorio.dibujar();
    EndTextureMode();
    Image imagen = LoadImageFromTexture(destino.texture);
    ImageFlipVertical(&imagen);
    ImageFormat(&imagen, PIXELFORMAT_UNCOMPRESSED_R8G8B8);
    const bool bien = ExportImage(imagen, argv[2]);
    UnloadImage(imagen);
    UnloadRenderTexture(destino);
    return bien ? 0 : 1;
}

int ejecutar(int argc, char** argv) {
    const Trazador trazador;
    if (!trazador.listo()) {
        std::fprintf(stderr, "No se pudo preparar el shader o el cielo\n");
        return 1;
    }
    if (argc > 1 && std::strcmp(argv[1], "--validar") == 0) return validar(trazador) == 0 ? 0 : 1;
    if (argc > 5 && std::strcmp(argv[1], "--captura") == 0) return capturar(trazador, argc, argv);
    Laboratorio(trazador).ejecutar();
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(argc > 1 ? FLAG_WINDOW_HIDDEN : FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Laboratorio de agujeros negros");
    SetWindowMinSize(1000, 640);
    const int codigo = ejecutar(argc, argv);
    CloseWindow();
    return codigo;
}

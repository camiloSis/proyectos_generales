// Visor de agujeros negros de Kerr-Newman. Sin argumentos abre la ventana; --ayuda lista las opciones.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <exception>
#include <filesystem>
#include <format>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Camara.h"
#include "Exportador.h"
#include "Imagen.h"
#include "Panel.h"
#include "Parametros.h"
#include "Prueba.h"
#include "Recorrido.h"
#include "Trazador.h"
#include "Ventana.h"

namespace {

const std::filesystem::path kRaiz = RAIZ;

struct Opciones {
    Parametros parametros;
    Recorrido recorrido;
    std::string captura, video;
    int ancho = 1280, alto = 720, fps = 30;
    int medir = 0;
    bool prueba = false, ayuda = false;
};

int entero(const std::string& nombre, const std::string& texto, int minimo, int maximo) {
    size_t leidos = 0;
    int valor = 0;
    try {
        valor = std::stoi(texto, &leidos);
    } catch (const std::exception&) {
        leidos = 0;
    }
    if (leidos == 0 || leidos != texto.size() || valor < minimo || valor > maximo)
        throw std::runtime_error(std::format("--{} debe ser un entero entre {} y {}", nombre, minimo, maximo));
    return valor;
}

Opciones leerOpciones(int argc, char** argv) {
    Opciones o;
    std::vector<std::pair<std::string, std::string>> cambios;
    for (int i = 1; i < argc; i++) {
        std::string nombre = argv[i];
        if (!nombre.starts_with("--")) throw std::runtime_error("no se entiende " + nombre + "; ver --ayuda");
        nombre.erase(0, 2);
        if (nombre == "ayuda") { o.ayuda = true; continue; }
        if (nombre == "prueba") { o.prueba = true; continue; }
        if (i + 1 == argc) throw std::runtime_error("falta el valor de --" + nombre);
        std::string valor = argv[++i];
        if (nombre == "captura") o.captura = valor;
        else if (nombre == "ancho") o.ancho = entero(nombre, valor, 16, 32768);
        else if (nombre == "alto") o.alto = entero(nombre, valor, 16, 32768);
        else if (nombre == "video") o.video = valor;
        else if (nombre == "fps") o.fps = entero(nombre, valor, 1, 240);
        else if (nombre == "recorrido") o.recorrido = cargarRecorrido(valor);
        else if (nombre == "medir") o.medir = entero(nombre, valor, 1, 1000);
        else if (nombre == "parametros") o.parametros = cargarParametros(valor);
        else cambios.emplace_back(nombre, valor);
    }
    // Lo escrito en la línea manda sobre los archivos, esté antes o después.
    for (const auto& [nombre, valor] : cambios) {
        poner(o.parametros, nombre, valor);
        for (Recorrido::Punto& punto : o.recorrido.puntos) poner(punto.parametros, nombre, valor);
    }
    if (!o.video.empty() && o.recorrido.puntos.empty()) throw std::runtime_error("--video necesita también --recorrido");
    return o;
}

void ayuda() {
    std::cout << "Uso: visor_kerr [opciones]\n\n"
                 "  --captura ARCHIVO.png   dibuja un cuadro, lo guarda y termina\n"
                 "  --recorrido ARCHIVO     lee un recorrido de cámara, para verlo en la ventana o exportarlo\n"
                 "  --video ARCHIVO.mp4     exporta el recorrido y termina\n"
                 "  --fps N                 cuadros por segundo del video (30)\n"
                 "  --ancho N, --alto N     tamaño de la ventana, la captura o el video (1280 x 720)\n"
                 "  --parametros ARCHIVO    lee los guardados desde el panel\n"
                 "  --prueba                compara la sombra con la teoría y termina\n"
                 "  --medir N               mide el tiempo de N cuadros y termina\n\n"
                 "Parámetros. Mandan sobre los de los archivos:\n";
    Parametros base;
    for (const Ajuste& a : ajustes())
        std::cout << std::format("  --{} N   {} (de {} a {}; {})\n", a.nombre, a.ayuda, a.minimo, a.maximo, base.*a.valor);
}

int escalar(int pixeles, float escala) { return std::max(1, static_cast<int>(std::lround(pixeles * escala))); }

void medir(Trazador& trazador, const Opciones& o, const Camara& camara) {
    int ancho = escalar(o.ancho, o.parametros.escala), alto = escalar(o.alto, o.parametros.escala);
    auto cuadro = [&] {
        trazador.dibujar(o.parametros, camara, ancho, alto);
        glFinish();  // espera a la tarjeta: sin esto se mediría solo lo que tarda en recibir la orden
    };
    for (int i = 0; i < 3; i++) cuadro();
    auto inicio = std::chrono::steady_clock::now();
    for (int i = 0; i < o.medir; i++) cuadro();
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - inicio).count() / o.medir;
    std::cout << std::format("{} x {}: {:.1f} ms por cuadro, {:.0f} FPS, en {}\n", ancho, alto, ms, 1000 / ms,
                             reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
}

// Nombre con la fecha y la hora, sin pisar un archivo anterior.
std::filesystem::path nombreLibre(const std::string& que, const std::string& extension) {
    std::time_t ahora = std::time(nullptr);
    char fecha[32];
    std::strftime(fecha, sizeof fecha, "%Y%m%d-%H%M%S", std::localtime(&ahora));
    std::filesystem::path nombre = std::format("{}-{}{}", que, fecha, extension);
    for (int i = 2; std::filesystem::exists(nombre); i++) nombre = std::format("{}-{}-{}{}", que, fecha, i, extension);
    return std::filesystem::absolute(nombre);
}

// Trabaja hasta terminar, avisando en la terminal cada 10 %.
void exportarTodo(Exportador& exportador) {
    auto inicio = std::chrono::steady_clock::now();
    for (int aviso = 1; !exportador.avanzar(0.2);) {
        if (exportador.progreso() * 10 < static_cast<float>(aviso)) continue;
        std::cout << std::format("{:.0f} %  {}\n", 100 * exportador.progreso(), exportador.estado()) << std::flush;
        aviso = static_cast<int>(exportador.progreso() * 10) + 1;
    }
    std::cout << std::format("Guardado {} en {:.1f} s\n", exportador.archivo().string(),
                             std::chrono::duration<double>(std::chrono::steady_clock::now() - inicio).count());
}

void usarVentana(Ventana& ventana, Trazador& trazador, Parametros& parametros, Camara& camara, const Recorrido& recorrido) {
    Panel panel(ventana);
    panel.recorrido() = recorrido;
    Exportador exportador(trazador);
    double antes = glfwGetTime();
    while (ventana.abierta()) {
        ventana.actualizar(!panel.usaRaton());
        double ahora = glfwGetTime();
        // Con tope: tras una pausa larga la cámara no debe saltar.
        float segundos = static_cast<float>(std::min(ahora - antes, 0.1));
        antes = ahora;

        int ancho = 0, alto = 0;
        ventana.tamano(ancho, alto);
        if (exportador.activo()) {
            try {
                if (exportador.avanzar(0.03)) panel.avisar("Guardado " + exportador.archivo().string());
            } catch (const std::exception& e) {
                panel.avisar(std::string("Error: ") + e.what());
            }
            if (!exportador.activo()) ventana.esperarMonitor(true);
        }
        if (ancho == 0 || alto == 0) {  // minimizada
            if (!exportador.activo()) glfwWaitEventsTimeout(0.1);
            continue;
        }

        // Mientras se exporta, la vista queda fija: toda la tarjeta gráfica es para eso.
        bool libre = !exportador.activo();
        constexpr float kSensibilidad = 0.003f;  // radianes por píxel
        if (libre) camara.girar(kSensibilidad * ventana.arrastreX(), -kSensibilidad * ventana.arrastreY());
        if (ventana.rueda() != 0) camara.cambiarVelocidad(ventana.rueda());
        if (ventana.recienPulsada(GLFW_KEY_F1)) panel.alternar();
        if (!panel.usaTeclado() && libre) {
            if (ventana.recienPulsada(GLFW_KEY_ESCAPE)) ventana.cerrar();
            auto eje = [&](int mas, int menos) { return static_cast<float>(ventana.abajo(mas) - ventana.abajo(menos)); };
            camara.mover(eje(GLFW_KEY_W, GLFW_KEY_S), eje(GLFW_KEY_D, GLFW_KEY_A), eje(GLFW_KEY_E, GLFW_KEY_Q), segundos, parametros);
        }

        if (libre) trazador.dibujar(parametros, camara, escalar(ancho, parametros.escala), escalar(alto, parametros.escala));
        const Lienzo& lienzo = trazador.lienzo();
        glBindFramebuffer(GL_READ_FRAMEBUFFER, lienzo.id());
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glBlitFramebuffer(0, 0, lienzo.ancho(), lienzo.alto(), 0, 0, ancho, alto, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, ancho, alto);
        Panel::Pedido pedido = panel.dibujar(parametros, camara, exportador);
        ventana.mostrar();

        if (pedido.recargar || ventana.recienPulsada(GLFW_KEY_F5)) {
            try {
                trazador.recargar();
                panel.error("");
                panel.avisar("Shaders recargados");
            } catch (const std::exception& e) {
                std::cerr << e.what() << std::flush;
                panel.error(e.what());
            }
        }
        if (pedido.cancelar) {
            exportador.cancelar();
            ventana.esperarMonitor(true);
            panel.avisar("Exportación cancelada");
        }
        if (pedido.capturar || pedido.imagen || pedido.video) {
            bool comoVentana = pedido.capturar || pedido.ancho == 0;
            int w = comoVentana ? ancho : pedido.ancho, h = comoVentana ? alto : pedido.alto;
            try {
                // Un video necesita medidas pares; la ventana puede tenerlas impares.
                if (pedido.video) exportador.video(panel.recorrido(), w / 2 * 2, h / 2 * 2, pedido.fps, nombreLibre("video", ".mp4"));
                else exportador.imagen(parametros, camara, w, h, nombreLibre(pedido.capturar ? "captura" : "imagen", ".png"));
                ventana.esperarMonitor(false);
            } catch (const std::exception& e) {
                panel.avisar(std::string("Error: ") + e.what());
            }
        }
    }
}

int ejecutar(Opciones o) {
    bool conVentana = o.captura.empty() && o.video.empty() && !o.prueba && !o.medir;
    Ventana ventana(conVentana ? o.ancho : 64, conVentana ? o.alto : 64, "Visor de Kerr", conVentana);
    if (o.prueba) return probarSombra(kRaiz, o.parametros.calidad) ? 1 : 0;

    Trazador trazador(kRaiz);
    Camara camara;
    camara.colocar(o.parametros);
    if (o.medir) medir(trazador, o, camara);
    if (!o.captura.empty()) {
        Exportador exportador(trazador);
        exportador.imagen(o.parametros, camara, o.ancho, o.alto, o.captura);
        exportarTodo(exportador);
    }
    if (!o.video.empty()) {
        Exportador exportador(trazador);
        exportador.video(o.recorrido, o.ancho, o.alto, o.fps, o.video);
        exportarTodo(exportador);
    }
    if (conVentana) usarVentana(ventana, trazador, o.parametros, camara, o.recorrido);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        Opciones opciones = leerOpciones(argc, argv);
        if (opciones.ayuda) {
            ayuda();
            return 0;
        }
        return ejecutar(opciones);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}

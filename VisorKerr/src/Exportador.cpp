#include "Exportador.h"

#include <spawn.h>
#include <sys/wait.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <format>
#include <stdexcept>

extern char** environ;

namespace {

constexpr int kMosaico = 512;  // píxeles por lado
constexpr size_t kEscriturasALaVez = 4;

// Ejecuta un programa y espera a que acabe. Sin pasar por la terminal: así no importa qué
// caracteres tengan los nombres de archivo.
void ejecutarPrograma(std::vector<std::string> orden) {
    std::vector<char*> argumentos;
    for (std::string& parte : orden) argumentos.push_back(parte.data());
    argumentos.push_back(nullptr);
    pid_t proceso = 0;
    if (int error = posix_spawnp(&proceso, argumentos[0], nullptr, nullptr, argumentos.data(), environ))
        throw std::runtime_error(std::format("no se pudo ejecutar {}: {}", orden[0], std::strerror(error)));
    int resultado = 0;
    waitpid(proceso, &resultado, 0);
    if (resultado != 0) throw std::runtime_error(orden[0] + " falló; el motivo está en la terminal");
}

void unirCuadros(const std::filesystem::path& carpeta, int cuadros, int fps, const std::filesystem::path& video) {
    std::string patron;
    for (char c : (carpeta / "cuadro-").string()) patron += c == '%' ? "%%" : std::string(1, c);
    try {
        ejecutarPrograma({"ffmpeg", "-y", "-nostdin", "-loglevel", "error", "-framerate", std::to_string(fps), "-i", patron + "%05d.png",
                          "-frames:v", std::to_string(cuadros), "-c:v", "libx264", "-crf", "16",
                          // yuv420p es lo que entienden todos los reproductores, y bt709 los colores de
                          // alta definición: sin decirlo, algunos los muestran algo cambiados.
                          "-vf", "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p", "-colorspace", "bt709",
                          "-color_primaries", "bt709", "-color_trc", "bt709", "-movflags", "+faststart",
                          std::filesystem::absolute(video).string()});
    } catch (const std::exception& e) {
        throw std::runtime_error(std::format("{}. Los cuadros están en {}", e.what(), carpeta.string()));
    }
}

}  // namespace

void Exportador::empezar(int ancho, int alto, const std::filesystem::path& archivo) {
    if (activo_) throw std::runtime_error("ya se está exportando");
    auto carpeta = std::filesystem::absolute(archivo).parent_path();
    // Mejor saberlo ahora que después de dibujar una hora.
    if (!std::filesystem::is_directory(carpeta)) throw std::runtime_error("no existe la carpeta " + carpeta.string());
    archivo_ = archivo;
    ancho_ = ancho;
    alto_ = alto;
    cuadro_ = 0;
    recorrido_ = {};
    cuadros_ = 1;
}

void Exportador::imagen(const Parametros& parametros, const Camara& camara, int ancho, int alto, const std::filesystem::path& archivo) {
    empezar(ancho, alto, archivo);
    parametros_ = parametros;
    camara_ = camara;
    prepararCuadro();
    activo_ = true;
}

void Exportador::video(const Recorrido& recorrido, int ancho, int alto, int fps, const std::filesystem::path& archivo) {
    if (recorrido.puntos.size() < 2) throw std::runtime_error("el recorrido necesita al menos dos puntos");
    if (ancho % 2 || alto % 2) throw std::runtime_error("el ancho y el alto de un video deben ser pares");
    empezar(ancho, alto, archivo);
    carpeta_ = std::filesystem::absolute(archivo);
    carpeta_.replace_filename(archivo.stem().string() + "_cuadros");
    std::filesystem::create_directories(carpeta_);
    recorrido_ = recorrido;
    fps_ = fps;
    cuadros_ = std::max(1, static_cast<int>(std::lround(recorrido.duracion() * static_cast<float>(fps))));
    prepararCuadro();
    activo_ = true;
}

int Exportador::mosaicos() const { return ((ancho_ + kMosaico - 1) / kMosaico) * ((alto_ + kMosaico - 1) / kMosaico); }

void Exportador::prepararCuadro() {
    if (!recorrido_.puntos.empty()) {
        // El tiempo sale del número de cuadro y no del reloj: tarde lo que tarde cada uno en
        // dibujarse, en el video el movimiento es parejo.
        parametros_ = recorrido_.en(static_cast<float>(cuadro_) / static_cast<float>(fps_));
        camara_.colocar(parametros_);
    }
    lado_ = std::max(1, static_cast<int>(std::lround(parametros_.muestras)));
    pixeles_.resize(static_cast<size_t>(ancho_) * alto_ * 3);
    indice_ = muestra_ = 0;
}

void Exportador::dibujarMuestra() {
    int columnas = (ancho_ + kMosaico - 1) / kMosaico;
    int x = indice_ % columnas * kMosaico, y = indice_ / columnas * kMosaico;
    if (muestra_ == 0) {
        mosaico_.ajustar(std::min(kMosaico, ancho_ - x), std::min(kMosaico, alto_ - y));
        glBindFramebuffer(GL_FRAMEBUFFER, mosaico_.id());
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    // Las muestras se reparten en una rejilla dentro del píxel; con una sola, cae en el centro.
    float dx = (static_cast<float>(muestra_ % lado_) + 0.5f) / static_cast<float>(lado_) - 0.5f;
    float dy = (static_cast<float>(muestra_ / lado_) + 0.5f) / static_cast<float>(lado_) - 0.5f;
    trazador_.acumular(parametros_, camara_, mosaico_, {ancho_, alto_, static_cast<float>(x) + dx, static_cast<float>(y) + dy});
    glFinish();
    if (++muestra_ < lado_ * lado_) return;

    guardarMosaico();
    muestra_ = 0;
    if (++indice_ == mosaicos()) terminarCuadro();
}

void Exportador::guardarMosaico() {
    int columnas = (ancho_ + kMosaico - 1) / kMosaico;
    int x0 = indice_ % columnas * kMosaico, y0 = indice_ / columnas * kMosaico;
    int ancho = mosaico_.ancho(), alto = mosaico_.alto();
    suma_.resize(static_cast<size_t>(ancho) * alto * 3);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, mosaico_.id());
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, ancho, alto, GL_RGB, GL_FLOAT, suma_.data());

    float reparto = 1.0f / static_cast<float>(lado_ * lado_);
    const float* origen = suma_.data();
    for (int y = 0; y < alto; y++) {
        // En OpenGL la primera fila es la de abajo; en un PNG, la de arriba.
        unsigned char* destino = &pixeles_[(static_cast<size_t>(alto_ - 1 - y0 - y) * ancho_ + x0) * 3];
        for (int i = 0; i < ancho * 3; i++) {
            float luz = std::clamp(*origen++ * reparto, 0.0f, 1.0f);
            *destino++ = static_cast<unsigned char>(std::lround(255 * std::pow(luz, 1 / 2.2f)));
        }
    }
}

void Exportador::terminarCuadro() {
    std::filesystem::path nombre = recorrido_.puntos.empty() ? archivo_ : carpeta_ / std::format("cuadro-{:05}.png", cuadro_);
    // Con demasiados pendientes se llenaría la memoria: se espera al más antiguo.
    if (escrituras_.size() >= kEscriturasALaVez) {
        std::future<void> primera = std::move(escrituras_.front());
        escrituras_.pop_front();
        primera.get();  // si falló, lanza aquí su error
    }
    escrituras_.push_back(std::async(std::launch::async, [pixeles = std::move(pixeles_), nombre, ancho = ancho_, alto = alto_] {
        guardarPng(pixeles, ancho, alto, nombre);
    }));
    pixeles_ = {};
    if (++cuadro_ < cuadros_) prepararCuadro();
}

bool Exportador::avanzar(double segundos) {
    if (!activo_) return false;
    using Reloj = std::chrono::steady_clock;
    auto hasta = Reloj::now() + std::chrono::duration<double>(segundos);
    auto lista = [&](std::future<void>& tarea) { return tarea.wait_until(hasta) == std::future_status::ready; };
    try {
        while (cuadro_ < cuadros_) {
            dibujarMuestra();
            if (Reloj::now() >= hasta) return false;
        }
        while (!escrituras_.empty()) {
            if (!lista(escrituras_.front())) return false;
            std::future<void> primera = std::move(escrituras_.front());
            escrituras_.pop_front();
            primera.get();
        }
        if (!recorrido_.puntos.empty()) {
            if (!union_.valid()) union_ = std::async(std::launch::async, unirCuadros, carpeta_, cuadros_, fps_, archivo_);
            if (!lista(union_)) return false;
            union_.get();
        }
    } catch (...) {
        cancelar();
        throw;
    }
    activo_ = false;
    return true;
}

void Exportador::cancelar() {
    // Al soltar las tareas se espera a que terminen los archivos a medio escribir.
    escrituras_.clear();
    union_ = {};
    activo_ = false;
}

float Exportador::progreso() const {
    float muestras = static_cast<float>(lado_ * lado_), total = static_cast<float>(mosaicos());
    float enCuadro = cuadro_ < cuadros_ ? (static_cast<float>(indice_) + static_cast<float>(muestra_) / muestras) / total : 0;
    return (static_cast<float>(cuadro_) + enCuadro) / static_cast<float>(cuadros_);
}

std::string Exportador::estado() const {
    if (cuadro_ == cuadros_) return union_.valid() ? "Uniendo los cuadros" : "Guardando";
    if (recorrido_.puntos.empty()) return std::format("Imagen de {} x {}", ancho_, alto_);
    return std::format("Cuadro {} de {}", cuadro_ + 1, cuadros_);
}

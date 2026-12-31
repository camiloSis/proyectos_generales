// Agregacion limitada por difusion (DLA) en 2D
//
// Compilar:  g++ -O2 -std=c++20 dla.cpp -o dla -lglfw -lGL
// Usar:      ./dla [particulas] [adherencia] [--sin-ventana]
//            ./dla 100000 1.0
//
// Teclas:    Espacio  pausa          Flechas arriba/abajo  velocidad
//            R        reiniciar      S  guardar dla.bmp    Esc  salir

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

struct Color { std::uint8_t r, g, b; };

// Color segun el orden de llegada: t = 0 (semilla) a t = 1 (ultima)
Color paleta(float t) {
    auto canal = [t](float fase) {
        return static_cast<std::uint8_t>(255 * (0.55f + 0.45f * std::cos(6.28318f * (0.8f * t + fase))));
    };
    return {canal(0.55f), canal(0.35f), canal(0.10f)};
}

class DLA {
public:
    struct Punto { float x, y; };

    DLA(int maximo, double adherencia, unsigned semilla)
        : maximo_(maximo), adherencia_(adherencia), azar_(semilla) {
        // El radio del grupo crece como N^(1/1.71); se deja espacio de sobra
        double esperado = std::pow(maximo, 1.0 / 1.71);
        alcance_ = std::clamp(static_cast<int>(esperado / 30), 30, 100);
        mitad_ = static_cast<int>(1.6 * esperado) + alcance_ + 20;
        lado_ = 2 * mitad_ + 1;
        distancia_.assign(static_cast<std::size_t>(lado_) * lado_, static_cast<float>(alcance_));
        puntos_.reserve(maximo);
        colores_.reserve(maximo);
        pegar(0, 0);
    }

    // Suelta una particula y la mueve hasta que se pega al grupo
    void agregar() {
        if (terminado()) return;
        int x, y;
        lanzar(x, y);

        while (true) {
            double r = std::hypot(x, y);
            if (r > 20 * (radio_ + 10)) { lanzar(x, y); continue; }  // se perdio

            float d = distanciaEn(x, y);
            if (d == 1.0f && prob_(azar_) < adherencia_) { pegar(x, y); return; }

            // Espacio libre garantizado alrededor de la particula
            double libre = std::max<double>(d, r - radio_ - 1) - 2;
            if (libre > 2) {
                // Lejos: un solo salto equivale a muchos pasos al azar
                double angulo = 2 * M_PI * prob_(azar_);
                x += static_cast<int>(std::lround(libre * std::cos(angulo)));
                y += static_cast<int>(std::lround(libre * std::sin(angulo)));
            } else {
                // Cerca: un paso a una celda vecina, si no esta ocupada
                static constexpr int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
                int k = static_cast<int>(azar_() >> 30);
                if (distanciaEn(x + DX[k], y + DY[k]) > 0) { x += DX[k]; y += DY[k]; }
            }
        }
    }

    bool terminado() const {
        return cantidad() >= maximo_ || radio_ + alcance_ + 2 >= mitad_;
    }
    int cantidad() const { return static_cast<int>(puntos_.size()); }
    double radio() const { return radio_; }
    const std::vector<Punto>& puntos() const { return puntos_; }
    const std::vector<Color>& colores() const { return colores_; }

    // Dimension fractal D: el radio de giro crece como N^(1/D).
    // Se ajusta una recta a log(radio) contra log(N).
    double dimension() const {
        if (logN_.size() < 5) return 0;
        double n = logN_.size(), sx = 0, sy = 0, sxx = 0, sxy = 0;
        for (std::size_t i = 0; i < logN_.size(); i++) {
            sx += logN_[i]; sy += logR_[i];
            sxx += logN_[i] * logN_[i]; sxy += logN_[i] * logR_[i];
        }
        return (n * sxx - sx * sx) / (n * sxy - sx * sy);
    }

    bool guardar(const std::string& ruta) const {
        const int m = static_cast<int>(radio_) + 10;
        const int escala = std::max(1, 1000 / (2 * m + 1));
        const int ancho = (2 * m + 1) * escala;
        const int fila = (ancho * 3 + 3) / 4 * 4;    // BMP: filas multiplo de 4
        std::vector<std::uint8_t> img(static_cast<std::size_t>(fila) * ancho, 10);
        for (std::size_t i = 0; i < puntos_.size(); i++) {
            int px = (static_cast<int>(puntos_[i].x) + m) * escala;
            int py = (static_cast<int>(puntos_[i].y) + m) * escala;
            for (int a = 0; a < escala; a++)
                for (int b = 0; b < escala; b++) {
                    std::size_t k = static_cast<std::size_t>(py + a) * fila + (px + b) * 3;
                    img[k] = colores_[i].b; img[k + 1] = colores_[i].g; img[k + 2] = colores_[i].r;
                }
        }
        std::uint8_t cab[54] = {'B', 'M'};
        auto poner = [&cab](int pos, std::uint32_t v) {
            for (int i = 0; i < 4; i++) cab[pos + i] = static_cast<std::uint8_t>(v >> (8 * i));
        };
        poner(2, 54 + static_cast<std::uint32_t>(img.size()));
        poner(10, 54); poner(14, 40); poner(18, ancho); poner(22, ancho);
        cab[26] = 1; cab[28] = 24;
        std::ofstream f(ruta, std::ios::binary);
        f.write(reinterpret_cast<const char*>(cab), 54);
        f.write(reinterpret_cast<const char*>(img.data()), static_cast<std::streamsize>(img.size()));
        return f.good();
    }

private:
    std::size_t indice(int x, int y) const {
        return static_cast<std::size_t>(y + mitad_) * lado_ + (x + mitad_);
    }
    // Distancia a la particula pegada mas cercana (0 = celda ocupada)
    float distanciaEn(int x, int y) const {
        if (std::abs(x) > mitad_ || std::abs(y) > mitad_) return static_cast<float>(alcance_);
        return distancia_[indice(x, y)];
    }

    // Punto al azar en un circulo apenas mayor que el grupo
    void lanzar(int& x, int& y) {
        double angulo = 2 * M_PI * prob_(azar_), r = radio_ + 5;
        x = static_cast<int>(std::lround(r * std::cos(angulo)));
        y = static_cast<int>(std::lround(r * std::sin(angulo)));
    }

    void pegar(int x, int y) {
        // Actualiza el mapa de distancias solo alrededor de la particula nueva
        for (int dy = -alcance_; dy <= alcance_; dy++)
            for (int dx = -alcance_; dx <= alcance_; dx++) {
                float d = std::sqrt(static_cast<float>(dx * dx + dy * dy));
                float& celda = distancia_[indice(x + dx, y + dy)];
                celda = std::min(celda, d);
            }
        colores_.push_back(paleta(static_cast<float>(cantidad()) / maximo_));
        puntos_.push_back({static_cast<float>(x), static_cast<float>(y)});
        radio_ = std::max(radio_, std::hypot(x, y));

        // Radio de giro, anotado cada vez que N crece 10 %
        sumaX_ += x; sumaY_ += y; sumaR2_ += static_cast<double>(x) * x + static_cast<double>(y) * y;
        double n = cantidad();
        if (n >= siguiente_) {
            double r2 = sumaR2_ / n - (sumaX_ * sumaX_ + sumaY_ * sumaY_) / (n * n);
            logN_.push_back(std::log(n));
            logR_.push_back(0.5 * std::log(r2));
            siguiente_ = n * 1.1;
        }
    }

    int maximo_, mitad_ = 0, lado_ = 0;
    int alcance_ = 30;   // hasta donde se conoce la distancia exacta (mas = saltos mas largos)
    double adherencia_, radio_ = 0;
    std::vector<float> distancia_;
    std::vector<Punto> puntos_;
    std::vector<Color> colores_;
    double sumaX_ = 0, sumaY_ = 0, sumaR2_ = 0, siguiente_ = 200;
    std::vector<double> logN_, logR_;
    std::mt19937 azar_;
    std::uniform_real_distribution<double> prob_{0.0, 1.0};
};

void resumen(const DLA& dla) {
    std::cout << "Particulas: " << dla.cantidad() << "  Radio: " << dla.radio()
              << "  Dimension fractal: " << dla.dimension() << '\n';
}

void dibujar(const DLA& dla, int ancho, int alto) {
    glViewport(0, 0, ancho, alto);
    glClearColor(0.03f, 0.03f, 0.05f, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    // La vista se aleja a medida que el grupo crece
    double m = dla.radio() * 1.08 + 10, aspecto = static_cast<double>(ancho) / alto;
    double mx = aspecto > 1 ? m * aspecto : m, my = aspecto > 1 ? m : m / aspecto;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-mx, mx, -my, my, -1, 1);

    glPointSize(static_cast<float>(std::ceil(alto / (2 * my))));   // sin huecos entre puntos
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(2, GL_FLOAT, 0, dla.puntos().data());
    glColorPointer(3, GL_UNSIGNED_BYTE, 0, dla.colores().data());
    glDrawArrays(GL_POINTS, 0, dla.cantidad());
}

int main(int argc, char** argv) {
    int maximo = 50000;
    double adherencia = 1.0;
    bool ventana = true;
    try {
        int pos = 0;
        for (int i = 1; i < argc; i++) {
            std::string s = argv[i];
            if (s == "--sin-ventana") ventana = false;
            else if (pos++ == 0) maximo = std::stoi(s);
            else adherencia = std::stod(s);
        }
    } catch (const std::exception&) { maximo = 0; }
    if (maximo < 1 || maximo > 2000000 || !(adherencia >= 0.001 && adherencia <= 1)) {
        std::cerr << "Uso: ./dla [particulas: 1 a 2000000] [adherencia: 0.001 a 1] [--sin-ventana]\n";
        return 1;
    }

    std::random_device rd;
    DLA dla(maximo, adherencia, rd());

    if (!ventana) {
        while (!dla.terminado()) dla.agregar();
        resumen(dla);
        return dla.guardar("dla.bmp") ? 0 : 1;
    }

    if (!glfwInit()) { std::cerr << "No se pudo iniciar GLFW\n"; return 1; }
    GLFWwindow* v = glfwCreateWindow(900, 900, "DLA", nullptr, nullptr);
    if (!v) { std::cerr << "No se pudo crear la ventana\n"; glfwTerminate(); return 1; }
    glfwMakeContextCurrent(v);
    glfwSwapInterval(1);

    // Estado que cambian las teclas
    struct Control { bool pausa = false, reiniciar = false, guardar = false; int porCuadro = 50; } control;
    glfwSetWindowUserPointer(v, &control);
    glfwSetKeyCallback(v, [](GLFWwindow* w, int tecla, int, int accion, int) {
        if (accion != GLFW_PRESS) return;
        auto& c = *static_cast<Control*>(glfwGetWindowUserPointer(w));
        if (tecla == GLFW_KEY_SPACE)  c.pausa = !c.pausa;
        if (tecla == GLFW_KEY_R)      c.reiniciar = true;
        if (tecla == GLFW_KEY_S)      c.guardar = true;
        if (tecla == GLFW_KEY_UP)     c.porCuadro = std::min(c.porCuadro * 2, 100000);
        if (tecla == GLFW_KEY_DOWN)   c.porCuadro = std::max(c.porCuadro / 2, 1);
        if (tecla == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
    });

    bool avisado = false;
    while (!glfwWindowShouldClose(v)) {
        if (control.reiniciar) {
            dla = DLA(maximo, adherencia, rd());
            control.reiniciar = avisado = false;
        }
        // Agrega particulas, pero sin pasar de 12 ms para no congelar la ventana
        double inicio = glfwGetTime();
        for (int i = 0; i < control.porCuadro && !control.pausa && !dla.terminado(); i++) {
            dla.agregar();
            if (glfwGetTime() - inicio > 0.012) break;
        }
        if (dla.terminado() && !avisado) { resumen(dla); avisado = true; }
        if (control.guardar) {
            std::cout << (dla.guardar("dla.bmp") ? "Guardado: dla.bmp\n" : "No se pudo guardar\n");
            control.guardar = false;
        }

        int ancho, alto;
        glfwGetFramebufferSize(v, &ancho, &alto);
        if (ancho > 0 && alto > 0) dibujar(dla, ancho, alto);
        std::string titulo = "DLA - " + std::to_string(dla.cantidad()) + " / " + std::to_string(maximo)
                           + (control.pausa ? " (pausa)" : "");
        glfwSetWindowTitle(v, titulo.c_str());
        glfwSwapBuffers(v);
        glfwPollEvents();
    }
    glfwTerminate();
}
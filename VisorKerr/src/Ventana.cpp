#include "Ventana.h"

#include <stdexcept>
#include <string>

Ventana::Ventana(int ancho, int alto, const char* titulo, bool visible) {
    if (!glfwInit()) {
        const char* motivo = "";
        glfwGetError(&motivo);
        throw std::runtime_error(std::string("no se pudo iniciar GLFW: ") + (motivo ? motivo : ""));
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, visible);
    glfwWindowHintString(GLFW_WAYLAND_APP_ID, "visor_kerr");
    ventana_ = glfwCreateWindow(ancho, alto, titulo, nullptr, nullptr);
    if (!ventana_) {
        const char* motivo = "";
        glfwGetError(&motivo);
        std::string texto = motivo ? motivo : "";
        glfwTerminate();
        throw std::runtime_error("no se pudo crear una ventana con OpenGL 3.3: " + texto);
    }
    glfwMakeContextCurrent(ventana_);
    glfwSwapInterval(1);  // al ritmo del monitor

    // GLFW avisa por funciones sueltas: el puntero permite llegar a este objeto desde ellas.
    glfwSetWindowUserPointer(ventana_, this);
    glfwSetKeyCallback(ventana_, [](GLFWwindow* v, int tecla, int, int accion, int) {
        if (accion == GLFW_PRESS) static_cast<Ventana*>(glfwGetWindowUserPointer(v))->pulsada_ = tecla;
    });
    glfwSetScrollCallback(ventana_, [](GLFWwindow* v, double, double y) {
        static_cast<Ventana*>(glfwGetWindowUserPointer(v))->rueda_ += static_cast<float>(y);
    });

    // OpenGL exige uno aunque no se use ningún vértice guardado. Se libera con la ventana.
    GLuint vertices = 0;
    glGenVertexArrays(1, &vertices);
    glBindVertexArray(vertices);
}

Ventana::~Ventana() {
    glfwDestroyWindow(ventana_);
    glfwTerminate();
}

void Ventana::actualizar(bool ratonLibre) {
    pulsada_ = -1;
    rueda_ = arrastreX_ = arrastreY_ = 0;
    glfwPollEvents();
    if (!ratonLibre) rueda_ = 0;

    bool boton = glfwGetMouseButton(ventana_, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS ||
                 glfwGetMouseButton(ventana_, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    if (!arrastrando_ && !ratonLibre) boton = false;
    double x = 0, y = 0;
    if (boton != arrastrando_) {
        // Al arrastrar se oculta el cursor y deja de chocar con los bordes. La posición cambia de
        // significado al ocultarlo, así que se toma después y este cuadro no cuenta.
        glfwSetInputMode(ventana_, GLFW_CURSOR, boton ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        arrastrando_ = boton;
    } else if (arrastrando_) {
        glfwGetCursorPos(ventana_, &x, &y);
        arrastreX_ = static_cast<float>(x - ratonX_);
        arrastreY_ = static_cast<float>(y - ratonY_);
    }
    glfwGetCursorPos(ventana_, &ratonX_, &ratonY_);
}

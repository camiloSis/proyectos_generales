#pragma once
#include <epoxy/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

// Ventana con OpenGL y lo que hace falta del teclado y el mouse.
class Ventana {
public:
    // Con visible = false solo sirve para tener OpenGL: capturas y pruebas.
    Ventana(int ancho, int alto, const char* titulo, bool visible);
    ~Ventana();
    Ventana(const Ventana&) = delete;
    Ventana& operator=(const Ventana&) = delete;

    bool abierta() const { return !glfwWindowShouldClose(ventana_); }
    void cerrar() { glfwSetWindowShouldClose(ventana_, GLFW_TRUE); }
    // false: no esperar al monitor, para exportar sin perder tiempo.
    void esperarMonitor(bool esperar) { glfwSwapInterval(esperar ? 1 : 0); }
    void mostrar() { glfwSwapBuffers(ventana_); }
    // Tamaño en píxeles reales, que con escalado del escritorio no es el de la ventana.
    void tamano(int& ancho, int& alto) const { glfwGetFramebufferSize(ventana_, &ancho, &alto); }

    GLFWwindow* id() { return ventana_; }

    // Atiende al sistema y actualiza lo de abajo. Una vez por cuadro. Con ratonLibre = false el mouse
    // lo está usando la interfaz: no se empieza a arrastrar ni cuenta la rueda.
    void actualizar(bool ratonLibre);
    bool abajo(int tecla) const { return glfwGetKey(ventana_, tecla) == GLFW_PRESS; }
    bool recienPulsada(int tecla) const { return tecla == pulsada_; }
    // Movimiento del mouse mientras se arrastra, y giro de la rueda, desde el cuadro anterior.
    float arrastreX() const { return arrastreX_; }
    float arrastreY() const { return arrastreY_; }
    float rueda() const { return rueda_; }

private:
    GLFWwindow* ventana_ = nullptr;
    int pulsada_ = -1;
    bool arrastrando_ = false;
    double ratonX_ = 0, ratonY_ = 0;
    float arrastreX_ = 0, arrastreY_ = 0, rueda_ = 0;
};

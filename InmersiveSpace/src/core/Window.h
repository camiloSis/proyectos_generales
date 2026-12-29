#pragma once

// Ventana y contexto gráfico. Debe crearse antes que cualquier recurso
// de la GPU y destruirse después.
class Window {
public:
    Window();  // lanza std::runtime_error si no se puede abrir
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
};

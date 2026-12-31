#pragma once
#include <string>

#include "Camara.h"
#include "Exportador.h"
#include "Parametros.h"
#include "Recorrido.h"
#include "Ventana.h"

// La interfaz: los controles a la derecha y las lecturas a la izquierda.
class Panel {
public:
    // Lo que se pidió con un botón y no le toca hacer al panel.
    struct Pedido {
        bool capturar = false;  // con el tamaño de la ventana
        bool imagen = false, video = false;
        int ancho = 0, alto = 0, fps = 30;  // 0: el de la ventana
        bool cancelar = false;
        bool recargar = false;
    };

    explicit Panel(Ventana& ventana);
    ~Panel();
    Panel(const Panel&) = delete;
    Panel& operator=(const Panel&) = delete;

    // Si la interfaz está usando el mouse o el teclado, la cámara no debe moverse. Son los del cuadro
    // anterior: ImGui lo decide al dibujar.
    bool usaRaton() const;
    bool usaTeclado() const;

    void alternar() { visible_ = !visible_; }
    // Una línea al pie de la ventana, durante unos segundos.
    void avisar(std::string texto);
    // Se queda a la vista, aunque la interfaz esté oculta, hasta que se borre con un texto vacío.
    void error(std::string texto) { error_ = std::move(texto); }

    Recorrido& recorrido() { return recorrido_; }

    // Dibuja sobre la ventana y aplica los cambios a los parámetros y a la cámara. Mientras se exporta
    // solo se puede cancelar.
    Pedido dibujar(Parametros& parametros, Camara& camara, const Exportador& exportador);

private:
    void lecturas(const Parametros& parametros, const Camara& camara) const;
    void controles(Parametros& parametros, Camara& camara, Pedido& pedido);
    void seccionCamara(Parametros& parametros, Camara& camara);
    void seccionArchivo(Parametros& parametros, Camara& camara);
    void seccionExportar(Parametros& parametros, Pedido& pedido);
    void seccionRecorrido(Parametros& parametros, Camara& camara, Pedido& pedido);
    void reproducir(Parametros& parametros, Camara& camara);
    void avance(const Exportador& exportador, Pedido& pedido) const;
    // Los botones Guardar y Cargar con su nombre de archivo. Los errores se muestran como aviso.
    template <typename Guardar, typename Cargar>
    void guardarYCargar(char (&nombre)[256], Guardar guardar, Cargar cargar);
    void mensajes() const;

    bool visible_ = true;
    char archivo_[256] = "parametros.txt";
    char archivoRecorrido_[256] = "recorrido.txt";
    int tamano_ = 1, fps_ = 0;  // posición en las listas del panel
    Recorrido recorrido_;
    float tramo_ = 3;            // segundos hasta el punto que se agregue
    float reproduccion_ = -1;    // por qué segundo va, o -1 si está detenida
    std::string aviso_, error_;
    double avisoHasta_ = 0;
};

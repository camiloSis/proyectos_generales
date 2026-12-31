#include "Trazador.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <numbers>

void dibujarPorFranjas(int ancho, int alto) {
    constexpr int kFilas = 90;
    glViewport(0, 0, ancho, alto);
    glEnable(GL_SCISSOR_TEST);
    for (int y = 0; y < alto; y += kFilas) {
        glScissor(0, y, ancho, std::min(kFilas, alto - y));
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glFlush();
    }
    glDisable(GL_SCISSOR_TEST);
}

Trazador::Trazador(const std::filesystem::path& raiz) : shader_(raiz / "shaders/visor.frag") {
    cieloCerca_ = cargarTextura(raiz / "assets/vialactea.jpg");
    cieloLejos_ = cargarTextura(raiz / "assets/andromeda.jpg");
    if (!cieloCerca_ || !cieloLejos_)
        std::cerr << "Faltan imágenes en " << (raiz / "assets").string() << ": se usará una cuadrícula como cielo.\n";
}

Trazador::~Trazador() {
    glDeleteTextures(1, &cieloCerca_);
    glDeleteTextures(1, &cieloLejos_);
}

void Trazador::dibujar(const Parametros& p, const Camara& camara, int ancho, int alto) {
    lienzo_.ajustar(ancho, alto);
    glBindFramebuffer(GL_FRAMEBUFFER, lienzo_.id());
    preparar(p, camara, {ancho, alto}, false);
    dibujarPorFranjas(ancho, alto);
}

void Trazador::acumular(const Parametros& p, const Camara& camara, const Lienzo& destino, const Encuadre& encuadre) {
    glBindFramebuffer(GL_FRAMEBUFFER, destino.id());
    preparar(p, camara, encuadre, true);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    dibujarPorFranjas(destino.ancho(), destino.alto());
    glDisable(GL_BLEND);
}

void Trazador::preparar(const Parametros& p, const Camara& camara, const Encuadre& encuadre, bool lineal) {
    shader_.usar();
    for (const Ajuste& ajuste : ajustes())
        if (ajuste.uniforme) shader_.poner(ajuste.nombre, p.*ajuste.valor);

    int modo = static_cast<int>(std::lround(p.modo));
    if (modo == 0 && (!cieloCerca_ || !cieloLejos_)) modo = 3;
    shader_.poner("modo", modo);
    shader_.poner("tamano", static_cast<float>(encuadre.ancho), static_cast<float>(encuadre.alto));
    shader_.poner("origen", encuadre.x, encuadre.y);
    shader_.poner("lineal", lineal ? 1 : 0);
    shader_.poner("tangente", std::tan(p.campo * std::numbers::pi_v<float> / 360.0f));
    shader_.poner("camara", camara.posicion());
    shader_.poner("frente", camara.frente());
    shader_.poner("derecha", camara.derecha());
    shader_.poner("arriba", camara.arriba());

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, cieloCerca_);
    shader_.poner("cieloCerca", 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, cieloLejos_);
    shader_.poner("cieloLejos", 1);
    glActiveTexture(GL_TEXTURE0);
}

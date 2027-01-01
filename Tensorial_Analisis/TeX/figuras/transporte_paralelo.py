"""Figura: transporte paralelo de un vector en la esfera unidad.

    python transporte_paralelo.py                genera transporte_paralelo.pdf
    python transporte_paralelo.py --interactivo  abre una ventana con deslizadores
"""
import sys
from pathlib import Path

import matplotlib

INTERACTIVO = "--interactivo" in sys.argv
if not INTERACTIVO:
    matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

plt.rcParams.update({"mathtext.fontset": "cm", "font.family": "STIXGeneral", "font.size": 12})
AZUL, ROJO, VERDE = "#1f4e79", "#b03a2e", "#4a7c3a"


def transportar(curva, v):
    """Transporte paralelo a lo largo de una curva (N, 3) de puntos de la esfera.

    En cada paso se aplica la rotación mínima que lleva un punto al siguiente;
    cuando el paso tiende a cero, es el transporte paralelo de la esfera.
    """
    salida = [np.asarray(v, float)]
    for p, q in zip(curva[:-1], curva[1:]):
        v = salida[-1]
        salida.append(v - (v @ q) / (1 + p @ q) * (p + q))
    return np.array(salida)


def arco(p, q, n=400):
    """Arco de círculo máximo entre dos puntos ortogonales."""
    t = np.linspace(0, np.pi / 2, n)[:, None]
    return np.cos(t) * np.asarray(p, float) + np.sin(t) * np.asarray(q, float)


def paralelo(theta, n=2001):
    f = np.linspace(0, 2 * np.pi, n)
    return np.column_stack([np.sin(theta) * np.cos(f), np.sin(theta) * np.sin(f), 0 * f + np.cos(theta)])


def angulo(v, w, normal):
    """Ángulo orientado de v a w, en grados, visto desde fuera de la esfera."""
    return np.degrees(np.arctan2(np.cross(v, w) @ normal, v @ w)) % 360


def esfera(ax, elev, azim):
    ax.clear()
    t, f = np.meshgrid(np.linspace(0, np.pi, 37), np.linspace(0, 2 * np.pi, 73))
    ax.plot_surface(np.sin(t) * np.cos(f), np.sin(t) * np.sin(f), np.cos(t), color="#e9edf2",
                    edgecolor="#cfd5db", lw=0.25, rstride=3, cstride=3, shade=False, zorder=1)
    ax.view_init(elev, azim)
    ax.set(xlim=(-0.8, 0.8), ylim=(-0.8, 0.8), zlim=(-0.8, 0.8))
    ax.set_box_aspect((1, 1, 1), zoom=1.2)
    ax.set_axis_off()


def flecha(ax, p, v, color, lw=1.6, z=5):
    ax.quiver(*p, *(0.34 * v), color=color, lw=lw, arrow_length_ratio=0.3, zorder=z)


def dibujar(ax, curva, v0, cuantas, vista, titulo):
    esfera(ax, *vista)
    V = transportar(curva, v0)
    ax.plot(*curva.T, color="#555555", lw=1.3, zorder=3)
    for i in np.linspace(0, len(curva) - 1, cuantas + 1).astype(int)[1:-1]:
        flecha(ax, curva[i], V[i], AZUL)
    flecha(ax, curva[0], V[0], VERDE, 2.6, 6)
    flecha(ax, curva[-1], V[-1], ROJO, 2.6, 6)
    giro = angulo(V[0], V[-1], curva[0])
    caja = ax.get_position()
    for t in [t for t in ax.figure.texts if t.get_gid() == str(id(ax))]:
        t.remove()
    ax.figure.text(caja.x0 + caja.width / 2, 0.94, titulo % giro, ha="center", gid=str(id(ax)))
    return giro


def triangulo():
    A, B, C = np.eye(3)[[2, 0, 1]]  # polo y dos puntos del ecuador
    return np.vstack([arco(A, B), arco(B, C)[1:], arco(C, A)[1:]]), B


TITULO_P = "(b) Paralelo: giro de $%.0f^\\circ$"


def figura():
    fig = plt.figure(figsize=(7.4, 3.7))
    a, b = (fig.add_subplot(1, 2, k, projection="3d", computed_zorder=False) for k in (1, 2))
    fig.subplots_adjust(0, 0, 1, 0.92, 0, 0)
    curva, v = triangulo()
    dibujar(a, curva, v, 12, (32, 45), "(a) Triángulo: giro de $%.0f^\\circ$")
    th = np.radians(40)
    dibujar(b, paralelo(th), [np.cos(th), 0, -np.sin(th)], 12, (55, 20), TITULO_P)
    return fig


def interactivo():
    from matplotlib.widgets import Slider
    fig = plt.figure(figsize=(6.5, 7))
    ax = fig.add_axes([0, 0.14, 1, 0.78], projection="3d", computed_zorder=False)
    s_t = Slider(fig.add_axes([0.25, 0.09, 0.5, 0.03]), "colatitud (°)", 5, 90, valinit=40)
    s_a = Slider(fig.add_axes([0.25, 0.04, 0.5, 0.03]), "ángulo inicial (°)", 0, 360, valinit=0)

    def actualizar(_=None):
        vista = (ax.elev, ax.azim) if actualizar.hecho else (55, 20)
        actualizar.hecho = True
        th, a = np.radians(s_t.val), np.radians(s_a.val)
        v = np.cos(a) * np.array([np.cos(th), 0, -np.sin(th)]) + np.sin(a) * np.array([0, 1, 0])
        dibujar(ax, paralelo(th), v, 16, vista, "Giro tras una vuelta: $%.1f^\\circ$")
        fig.canvas.draw_idle()

    actualizar.hecho = False
    s_t.on_changed(actualizar)
    s_a.on_changed(actualizar)
    actualizar()
    return fig, s_t, s_a


if __name__ == "__main__":
    if INTERACTIVO:
        controles = interactivo()  # la referencia mantiene activos los deslizadores
        plt.show()
    else:
        figura().savefig(Path(__file__).with_suffix(".pdf"))

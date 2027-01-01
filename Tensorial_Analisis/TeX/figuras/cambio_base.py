"""Figura: el mismo vector descrito en dos bases distintas.

    python cambio_base.py                genera cambio_base.pdf
    python cambio_base.py --interactivo  abre una ventana con deslizadores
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

V = np.array([2.0, 1.0])  # componentes en la base ortonormal
AZUL, ROJO, GRIS = "#1f4e79", "#b03a2e", "#c8c8c8"


def componentes(P, v=V):
    """Componentes contravariantes y covariantes en la base dada por las columnas de P."""
    return np.linalg.solve(P, v), P.T @ v


def flecha(ax, a, b, color, ancho=2.0, z=3):
    ax.annotate("", xy=b, xytext=a, zorder=z,
                arrowprops=dict(arrowstyle="-|>", color=color, lw=ancho,
                                shrinkA=0, shrinkB=0, mutation_scale=14))


def dibujar(ax, P, nombres, titulo):
    ax.clear()
    e1, e2 = P[:, 0], P[:, 1]
    contra, cov = componentes(P)
    for k in range(-8, 9):  # cuadrícula de la base
        for o, d in ((k * e2, e1), (k * e1, e2)):
            ax.plot(*np.column_stack([o - 12 * d, o + 12 * d]), color=GRIS, lw=0.6, zorder=0)
    a, b = contra[0] * e1, contra[1] * e2
    for p in (a, b):  # paralelogramo que da las componentes
        ax.plot(*np.column_stack([p, V]), color=AZUL, lw=1.2, ls="--", zorder=2)
    flecha(ax, (0, 0), e1, AZUL)
    flecha(ax, (0, 0), e2, AZUL)
    flecha(ax, (0, 0), V, ROJO, 2.6, 4)
    caja = dict(facecolor="white", edgecolor="none", pad=1)
    ax.text(*(e1 * 0.6 + [0, -0.27]), nombres[0], color=AZUL, ha="center", bbox=caja, zorder=5)
    ax.text(*(e2 * 0.6 + [-0.24, 0.12]), nombres[1], color=AZUL, ha="center", bbox=caja, zorder=5)
    ax.text(V[0] + 0.1, V[1] + 0.08, r"$\mathbf{v}$", color=ROJO, bbox=caja, zorder=5)
    ax.set(xlim=(-0.6, 2.7), ylim=(-0.6, 1.7), aspect="equal", xticks=[], yticks=[])
    ax.set_title(titulo)
    ax.set_xlabel("contravariantes: (%.3g, %.3g)\ncovariantes: (%.3g, %.3g)" % (*contra, *cov))


def figura():
    fig, ejes = plt.subplots(1, 2, figsize=(7.2, 3.3))
    dibujar(ejes[0], np.eye(2), (r"$\mathbf{e}_1$", r"$\mathbf{e}_2$"), "Base original")
    dibujar(ejes[1], np.array([[1.0, 1.0], [0.0, 1.0]]),
            (r"$\mathbf{e}'_1$", r"$\mathbf{e}'_2$"), "Base nueva")
    fig.tight_layout()
    return fig


def interactivo():
    from matplotlib.widgets import Slider

    fig, ax = plt.subplots(figsize=(7, 6))
    fig.subplots_adjust(bottom=0.34)
    defs = [("ángulo de $e'_1$ (°)", -40, 40, 0), ("longitud de $e'_1$", 0.4, 2, 1),
            ("ángulo de $e'_2$ (°)", 50, 130, 50), ("longitud de $e'_2$", 0.4, 2, 1)]
    ds = [Slider(fig.add_axes([0.28, 0.16 - 0.04 * i, 0.55, 0.03]), n, a, b, valinit=c)
          for i, (n, a, b, c) in enumerate(defs)]

    def actualizar(_=None):
        t1, l1, t2, l2 = (d.val for d in ds)
        t1, t2 = np.radians([t1, t2])
        P = np.array([[l1 * np.cos(t1), l2 * np.cos(t2)], [l1 * np.sin(t1), l2 * np.sin(t2)]])
        dibujar(ax, P, (r"$\mathbf{e}'_1$", r"$\mathbf{e}'_2$"),
                "El vector no cambia; sus componentes, sí")
        fig.canvas.draw_idle()

    for d in ds:
        d.on_changed(actualizar)
    actualizar()
    return fig, ds


if __name__ == "__main__":
    if INTERACTIVO:
        _ref = interactivo()
        plt.show()
    else:
        figura().savefig(Path(__file__).with_suffix(".pdf"))

"""Figura: deformación isométrica del catenoide en el helicoide, a través de superficies mínimas.

    python catenoide_helicoide.py                genera catenoide_helicoide.pdf
    python catenoide_helicoide.py --interactivo  abre una ventana con un control deslizante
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


def superficie(u, v, t):
    """r = cos(t) catenoide + sen(t) helicoide; la métrica es cosh^2(v)(du^2+dv^2) para todo t."""
    c, s = np.cos(t), np.sin(t)
    return (c * np.cosh(v) * np.cos(u) + s * np.sinh(v) * np.sin(u),
            c * np.cosh(v) * np.sin(u) - s * np.sinh(v) * np.cos(u),
            c * v + s * u)


lin_u, lin_v = np.linspace(-np.pi, np.pi, 97), np.linspace(-1.25, 1.25, 31)
U, V = np.meshgrid(lin_u, lin_v)


def dibujar(ax, t):
    ax.clear()
    ax.plot_surface(*superficie(U, V, t), rstride=3, cstride=4, color="#9fb8d1", edgecolor=AZUL,
                    linewidth=0.3, alpha=0.78, shade=True)
    ax.plot(*superficie(lin_u, 0 * lin_u, t), color=ROJO, lw=2.2, zorder=10)
    ax.plot(*superficie(0 * lin_v, lin_v, t), color=VERDE, lw=2.2, zorder=10)
    ax.set(xlim=(-1.9, 1.9), ylim=(-1.9, 1.9), zlim=(-3.2, 3.2))
    ax.set_box_aspect((1.9, 1.9, 3.2), zoom=1.08)   # misma escala en los tres ejes
    ax.view_init(22, -50)
    ax.set_axis_off()
    ax.patch.set_alpha(0)


if INTERACTIVO:
    from matplotlib.widgets import Slider

    fig = plt.figure(figsize=(6, 7))
    ax = fig.add_axes([0, 0.1, 1, 0.9], projection="3d")
    control = Slider(fig.add_axes([0.2, 0.04, 0.6, 0.03]), r"$\vartheta$ (°)", 0, 90, valinit=0)
    control.on_changed(lambda g: (dibujar(ax, np.radians(g)), fig.canvas.draw_idle()))
    dibujar(ax, 0)
    plt.show()
else:
    fig = plt.figure(figsize=(7.2, 4.0))
    for k, (g, nombre) in enumerate(((0, "(a) catenoide"), (45, r"(b) $\vartheta=45^\circ$"), (90, "(c) helicoide"))):
        ax = fig.add_axes([(k + 0.5) / 3 - 0.27, 0.05, 0.54, 0.97], projection="3d")
        dibujar(ax, np.radians(g))
        fig.text((k + 0.5) / 3, 0.02, nombre, ha="center")
    fig.savefig(Path(__file__).with_suffix(".pdf"))

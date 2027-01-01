"""Figura: vector de esfuerzo sobre un plano que gira y círculos de Mohr.

    python circulo_mohr.py                genera circulo_mohr.pdf
    python circulo_mohr.py --interactivo  abre una ventana con deslizadores

Estado plano: la tercera tensión principal es nula. Esfuerzos en MPa.
La normal del plano es n = (cos alfa, sen alfa) y la cizalladura se mide
a lo largo de m = (-sen alfa, cos alfa).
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


def componentes(sx, sy, txy, alfa):
    """Vector de esfuerzo y sus partes normal y tangencial."""
    s = np.array([[sx, txy], [txy, sy]])
    n = np.array([np.cos(alfa), np.sin(alfa)])
    m = np.array([-n[1], n[0]])
    t = s @ n
    return n, m, t, n @ t, m @ t


def circulo(ax, a, b, **kw):
    w = np.linspace(0, 2 * np.pi, 400)
    ax.plot((a + b) / 2 + abs(a - b) / 2 * np.cos(w), abs(a - b) / 2 * np.sin(w), **kw)


def dibujar(ax1, ax2, sx, sy, txy, grados):
    ax1.clear(), ax2.clear()
    alfa = np.radians(grados)
    n, m, t, sn, tau = componentes(sx, sy, txy, alfa)
    c, R = (sx + sy) / 2, np.hypot((sx - sy) / 2, txy)
    p1, p2 = c + R, c - R
    escala = 1.5 / max(abs(p1), abs(p2), 1e-9)

    w = np.linspace(0, 2 * np.pi, 400)
    e = np.array([[sx, txy], [txy, sy]]) @ np.array([np.cos(w), np.sin(w)]) * escala
    ax1.plot(*e, color="0.6", lw=1, ls="--")
    ax1.fill(*np.array([1.3 * m, -1.3 * m, -1.3 * m - 0.22 * n, 1.3 * m - 0.22 * n]).T, color="0.88")
    ax1.plot(*np.array([1.3 * m, -1.3 * m]).T, color="black", lw=1.5)

    def flecha(v, color, grosor=2.0):
        ax1.annotate("", v, (0, 0), arrowprops=dict(arrowstyle="-|>", color=color, lw=grosor,
                                                    shrinkA=0, shrinkB=0))

    flecha(0.75 * n, "black", 1.3)
    flecha(escala * t, AZUL)
    ax1.plot(*np.array([escala * sn * n, escala * t]).T, color=ROJO, lw=1.2, ls=":")
    ax1.plot(*np.array([0 * n, escala * sn * n]).T, color=VERDE, lw=1.2, ls=":")
    ax1.text(*(0.72 * n - 0.2 * m), r"$\mathbf{n}$", ha="center", va="center")
    ax1.text(*(escala * t * 1.12), r"$\mathbf{t}$", color=AZUL, ha="center", va="center")
    ax1.set(xlim=(-1.8, 1.8), ylim=(-1.7, 1.7), aspect="equal", xlabel="$x$", ylabel="$y$",
            xticks=[], yticks=[])
    ax1.set_title(rf"(a) Plano con $\alpha={grados:.0f}^\circ$", fontsize=12)
    ax1.spines[["top", "right"]].set_visible(False)

    for a, b in ((p1, 0), (p2, 0)):
        circulo(ax2, a, b, color="0.6", lw=1.1)
    circulo(ax2, p1, p2, color=AZUL, lw=2)
    ax2.axhline(0, color="black", lw=0.8)
    ax2.axvline(0, color="black", lw=0.8)
    ax2.plot([c, sx], [0, txy], color="0.5", lw=1, ls="--")
    ax2.plot(sx, txy, "o", color="0.35", ms=5)
    ax2.plot([c, sn], [0, tau], color=ROJO, lw=1.4)
    ax2.plot(sn, tau, "o", color=ROJO, ms=7)
    ax2.plot([p1, p2], [0, 0], "s", color=AZUL, ms=5)
    L = 0.07 * max(R, 1e-9)
    ax2.text(sx + L, txy + L, r"$\alpha=0$", color="0.35", va="bottom")
    ax2.text(sn + 1.5 * L, tau - L, r"$(\sigma_n,\,\tau)$", color=ROJO, va="top")
    ax2.text(p1 + L, L, r"$\sigma_1$" if p1 > 0 else r"$\sigma_2$", color=AZUL, va="bottom")
    ax2.text(p2 - L, L, r"$\sigma_3$" if p2 < 0 else r"$\sigma_2$", color=AZUL, va="bottom", ha="right")
    lo, hi = min(p2, 0), max(p1, 0)
    M = 0.28 * (hi - lo) + 1e-9
    ax2.set(xlim=(lo - M, hi + 1.3 * M), ylim=(-(hi - lo) / 2 - M / 2, (hi - lo) / 2 + M / 2), aspect="equal",
            xlabel=r"$\sigma_n$ (MPa)", ylabel=r"$\tau$ (MPa)")
    ax2.set_title(rf"(b) $\sigma_n={sn:.1f}$, $\tau={tau:.1f}$", fontsize=12)
    ax2.spines[["top", "right"]].set_visible(False)


fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(9.2, 4.3))
INICIAL = (70.0, 10.0, 40.0, 60.0)
dibujar(ax1, ax2, *INICIAL)
fig.tight_layout(w_pad=2.5)

if INTERACTIVO:
    from matplotlib.widgets import Slider

    fig.subplots_adjust(bottom=0.36)
    rangos = ((r"$\sigma_{xx}$", -100, 100), (r"$\sigma_{yy}$", -100, 100),
              (r"$\sigma_{xy}$", -100, 100), (r"$\alpha$ (°)", 0, 180))
    barras = [Slider(fig.add_axes([0.2, 0.19 - 0.05 * i, 0.6, 0.03]), nombre, a, b, valinit=v)
              for i, ((nombre, a, b), v) in enumerate(zip(rangos, INICIAL))]

    def actualizar(_):
        dibujar(ax1, ax2, *(b.val for b in barras))
        fig.canvas.draw_idle()

    for b in barras:
        b.on_changed(actualizar)
    plt.show()
else:
    for g in (0, 26.565, 60, 71.565):
        print(g, [round(float(v), 2) for v in componentes(*INICIAL[:3], np.radians(g))[3:]])
    fig.savefig(Path(__file__).with_suffix(".pdf"), bbox_inches="tight")

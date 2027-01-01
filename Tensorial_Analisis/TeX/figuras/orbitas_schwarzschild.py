"""Figura: potencial efectivo y órbita con precesión en la métrica de Schwarzschild.

    python orbitas_schwarzschild.py                genera orbitas_schwarzschild.pdf
    python orbitas_schwarzschild.py --interactivo  abre una ventana con deslizadores

Longitudes en unidades de M (G = c = 1). La órbita se describe con r = p/(1 + e cos chi).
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


def potencial(r, L2):
    """Cuadrado del potencial efectivo por unidad de masa."""
    return (1 - 2 / r) * (1 + L2 / r**2)


def constantes(p, e):
    """Energía y momento angular por unidad de masa, al cuadrado."""
    d = p - 3 - e**2
    return ((p - 2) ** 2 - 4 * e**2) / (p * d), p**2 / d


def orbita(p, e, vueltas, n=6000):
    """Integra dphi/dchi con la regla del trapecio; exige p > 6 + 2e."""
    chi = np.linspace(0, 2 * np.pi * vueltas, n)
    f = np.sqrt(p / (p - 6 - 2 * e * np.cos(chi)))
    phi = np.concatenate([[0], np.cumsum((f[1:] + f[:-1]) / 2 * np.diff(chi))])
    return p / (1 + e * np.cos(chi)), phi


def avance(p, e):
    """Avance del pericentro por vuelta, en grados."""
    return np.degrees(orbita(p, e, 1)[1][-1] - 2 * np.pi)


def dibujar(ax1, ax2, p, e):
    ax1.clear(), ax2.clear()
    E2, L2 = constantes(p, e)
    r = np.linspace(2, 45, 1500)
    ax1.plot(r, potencial(r, L2), color=AZUL, lw=2, label=rf"$L^2={L2:.1f}$")
    ax1.plot(r, potencial(r, 12.0), color=VERDE, lw=1.6, ls="--", label="$L^2=12$")
    ax1.plot(6, potencial(6.0, 12.0), "o", color=VERDE, ms=6)
    ax1.annotate("$r=6$", (6, potencial(6.0, 12.0)), (7.5, 0.84), color=VERDE,
                 arrowprops=dict(arrowstyle="-", color=VERDE, lw=0.8))
    ax1.plot([p / (1 + e), p / (1 - e)], [E2, E2], color=ROJO, lw=2)
    ax1.text(p, E2 + 0.006, r"$\mathcal{E}^2$", color=ROJO, va="bottom")
    ax1.set(xlim=(2, 45), ylim=(0.8, 1.25), xlabel="$r/M$", ylabel="$V^2$")
    ax1.set_title("(a) Potencial efectivo", fontsize=12)
    ax1.legend(frameon=False, loc="upper right")
    ax1.spines[["top", "right"]].set_visible(False)

    r, phi = orbita(p, e, 5)
    ax2.plot(r * np.cos(phi), r * np.sin(phi), color=AZUL, lw=1.3)
    for k in range(5):
        i = np.searchsorted(np.linspace(0, 10 * np.pi, r.size), 2 * np.pi * k)
        ax2.plot(r[i] * np.cos(phi[i]), r[i] * np.sin(phi[i]), "o", color=ROJO, ms=5)
    ax2.add_patch(plt.Circle((0, 0), 2, color="black"))
    R = 1.08 * p / (1 - e)
    ax2.set(xlim=(-R, R), ylim=(-R, R), aspect="equal", xlabel="$x/M$", ylabel="$y/M$")
    ax2.set_title(rf"(b) Órbita: avance de {avance(p, e):.0f}$^\circ$ por vuelta", fontsize=12)


fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(9.2, 4.1))
P0, E0 = 19.0, 0.5
dibujar(ax1, ax2, P0, E0)
fig.tight_layout(w_pad=2.5)

if INTERACTIVO:
    from matplotlib.widgets import Slider

    fig.subplots_adjust(bottom=0.27)
    sp = Slider(fig.add_axes([0.2, 0.10, 0.6, 0.03]), "$p/M$", 8.5, 60, valinit=P0)
    se = Slider(fig.add_axes([0.2, 0.04, 0.6, 0.03]), "$e$", 0.0, 0.8, valinit=E0)

    def actualizar(_):
        dibujar(ax1, ax2, sp.val, se.val)
        fig.canvas.draw_idle()

    sp.on_changed(actualizar)
    se.on_changed(actualizar)
    plt.show()
else:
    print(f"E^2, L^2 = {constantes(P0, E0)}; avance = {avance(P0, E0):.1f} grados")
    a = 5.79e7 / 1.48
    print(f"Mercurio: {avance(a * (1 - 0.2056**2), 0.2056) * 3600 * 100 * 365.25 / 88:.1f} segundos de arco por siglo")
    fig.savefig(Path(__file__).with_suffix(".pdf"), bbox_inches="tight")

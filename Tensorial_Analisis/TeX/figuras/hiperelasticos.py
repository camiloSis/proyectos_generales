"""Figura: respuesta de tres materiales hiperelásticos incompresibles con el mismo módulo G.

    python hiperelasticos.py                genera hiperelasticos.pdf
    python hiperelasticos.py --interactivo  abre la figura en una ventana

Las constantes son ilustrativas: no corresponden a ningún ensayo.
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

# W = suma de mu_r/alfa_r (l1^a + l2^a + l3^a - 3), con suma de mu_r alfa_r = 2G y G = 1
MU2 = 0.002
MODELOS = (("neo-Hooke", AZUL, "-", ((2.0, 2.0 / 2),)),
           ("Mooney-Rivlin", VERDE, "--", ((2.0, 0.8), (-2.0, -0.2))),
           ("Ogden", ROJO, "-.", ((1.5, (2 - 6 * MU2) / 1.5), (6.0, MU2))))


def traccion(l, pares):
    """Esfuerzo nominal en tracción simple."""
    return sum(m * (l ** (a - 1) - l ** (-a / 2 - 1)) for a, m in pares)


def globo(l, pares):
    """p r0 / (2 t0) de un globo esférico delgado."""
    return sum(m * (l ** (a - 3) - l ** (-2 * a - 3)) for a, m in pares)


fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(7.4, 3.3))
l1, l2 = np.linspace(1, 5, 500), np.linspace(1, 5, 4001)
for nombre, color, trazo, pares in MODELOS:
    assert abs(sum(a * m for a, m in pares) - 2) < 1e-12
    ax1.plot(l1, traccion(l1, pares), color=color, ls=trazo, lw=1.9)
    p = globo(l2, pares)
    ax2.plot(l2, p, color=color, ls=trazo, lw=1.9)
    giro = l2[1:-1][np.diff(np.sign(np.diff(p))) != 0]
    print(f"{nombre}: P(4) = {traccion(4.0, pares):.3f}; extremos de p en", np.round(giro, 3),
          np.round(globo(giro, pares), 3))
ax1.plot(l1, 3 * (l1 - 1), color="0.5", lw=1, ls=":")
ax1.text(2.12, 4.35, "lineal", color="0.4", ha="right")
ax1.text(4.1, 5.4, "Ogden", color=ROJO, ha="right")
ax1.text(3.4, 3.62, "neo-Hooke", color=AZUL, ha="right")
ax1.text(3.2, 1.95, "Mooney-Rivlin", color=VERDE, ha="left")
ax1.set(xlim=(1, 5), ylim=(0, 6), xlabel=r"alargamiento $\lambda$", ylabel=r"esfuerzo nominal $/\,G$", title="(a) Tracción simple")
ax2.text(3.9, 0.13, "neo-Hooke", color=AZUL)
ax2.text(3.55, 1.02, "Mooney-Rivlin", color=VERDE, ha="right")
ax2.text(4.35, 0.39, "Ogden", color=ROJO, ha="left")
ax2.set(xlim=(1, 5), ylim=(0, 1.3), xlabel=r"alargamiento $\lambda=r/r_0$", ylabel=r"$p\,r_0/(2\,t_0\,G)$", title="(b) Inflado de un globo")
for ax in (ax1, ax2):
    ax.title.set_fontsize(12)
    ax.spines[["top", "right"]].set_visible(False)
fig.tight_layout()

if INTERACTIVO:
    plt.show()
else:
    fig.savefig(Path(__file__).with_suffix(".pdf"))

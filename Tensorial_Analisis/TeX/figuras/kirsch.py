"""Figura: esfuerzos alrededor de un agujero circular en una placa a tracción (Kirsch).

    python kirsch.py                genera kirsch.pdf
    python kirsch.py --interactivo  abre la figura en una ventana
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
AZUL, ROJO = "#1f4e79", "#b03a2e"


def kirsch(r, f):
    """Componentes polares (rr, ff, rf) entre la tracción S; r en unidades del radio del agujero."""
    q = 1 / r**2
    rr = (1 - q) / 2 + (1 + 3 * q**2 - 4 * q) / 2 * np.cos(2 * f)
    ff = (1 + q) / 2 - (1 + 3 * q**2) / 2 * np.cos(2 * f)
    rf = -(1 - 3 * q**2 + 2 * q) / 2 * np.sin(2 * f)
    return rr, ff, rf


r, f = np.meshgrid(np.geomspace(1, 6, 300), np.linspace(0, 2 * np.pi, 721))
rr, ff, rf = kirsch(r, f)
xx = rr * np.cos(f) ** 2 + ff * np.sin(f) ** 2 - 2 * rf * np.sin(f) * np.cos(f)

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(9.2, 4.0), gridspec_kw={"width_ratios": [1.15, 1]})
niveles = np.arange(-0.25, 3.01, 0.25)
norma = matplotlib.colors.TwoSlopeNorm(1, -0.25, 3)
mapa = ax1.contourf(r * np.cos(f), r * np.sin(f), xx, niveles, cmap="RdBu_r", norm=norma, extend="both")
ax1.contour(r * np.cos(f), r * np.sin(f), xx, niveles, colors="white", linewidths=0.4)
ax1.add_patch(plt.Circle((0, 0), 1, fc="white", ec="black", lw=1.2))
ax1.set(xlim=(-3, 3), ylim=(-3, 3), aspect="equal", xlabel="$x/a$", ylabel="$y/a$",
        title=r"(a) Esfuerzo $\sigma_{xx}/S$")
fig.colorbar(mapa, ax=ax1, ticks=[0, 1, 2, 3], fraction=0.046, pad=0.04)

x = np.linspace(1, 5, 400)
ax2.axhline(1, color="0.35", ls=":", lw=1.2)
ax2.axhline(0, color="0.35", lw=0.8)
ax2.plot(x, kirsch(x, np.pi / 2)[1], color=ROJO, lw=2)
ax2.plot(x, kirsch(x, 0.0)[1], color=AZUL, lw=2, ls="--")
ax2.text(1.45, 1.75, r"$\varphi=90^\circ$", color=ROJO)
ax2.text(1.45, -0.45, r"$\varphi=0$", color=AZUL)
ax2.set(xlabel="$r/a$", ylabel=r"$\sigma_{\varphi\varphi}/S$", xlim=(1, 5), ylim=(-1.2, 3.2),
        title="(b) Esfuerzo circunferencial")
ax2.spines[["top", "right"]].set_visible(False)
for ax in (ax1, ax2):
    ax.title.set_fontsize(12)
fig.tight_layout(w_pad=2)

if INTERACTIVO:
    plt.show()
else:
    fig.savefig(Path(__file__).with_suffix(".pdf"), bbox_inches="tight")

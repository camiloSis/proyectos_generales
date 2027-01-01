"""Figura: bulbo de presiones bajo una carga concentrada (Boussinesq).

    python boussinesq.py                genera boussinesq.pdf
    python boussinesq.py --interactivo  abre la figura en una ventana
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

CARGA = 1000.0                  # kN


def presion(r, z):
    """Esfuerzo vertical de compresión, en kPa; r y z en metros."""
    return 3 * CARGA * z**3 / (2 * np.pi * (r**2 + z**2) ** 2.5)


r, z = np.meshgrid(np.linspace(-5, 5, 801), np.linspace(0.01, 8, 801))
niveles = [5, 10, 20, 50, 100, 200, 500]
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(9.2, 4.3))
p = presion(r, z)
ax1.contourf(r, z, p, [*niveles, 1e9], colors=plt.cm.Blues(np.linspace(0.12, 0.85, len(niveles))))
lineas = ax1.contour(r, z, p, niveles, colors=AZUL, linewidths=0.9)
ax1.clabel(lineas, niveles[1:5], fontsize=9, manual=[(0, np.sqrt(3 * CARGA / (2 * np.pi * s))) for s in niveles[1:5]])
ax1.annotate("", (0, 0), (0, -1.3), arrowprops=dict(arrowstyle="-|>", color=ROJO, lw=2), annotation_clip=False)
ax1.text(0.25, -0.75, "$P$", color=ROJO, va="center")
ax1.axhline(0, color="black", lw=1.5)
ax1.set(xlim=(-5, 5), ylim=(8, -1.5), aspect="equal", xlabel="distancia horizontal (m)", ylabel="profundidad $z$ (m)",
        yticks=range(0, 9, 2))
ax1.set_title("(a) Líneas de igual $-\\sigma_{zz}$ (kPa)", fontsize=12)

x = np.linspace(-5, 5, 500)
for prof, color, estilo in ((2, AZUL, "-"), (3, ROJO, "--"), (5, VERDE, "-.")):
    ax2.plot(x, presion(x, prof), color=color, ls=estilo, lw=1.9, label=f"$z={prof}$ m")
ax2.legend(frameon=False)
ax2.set(xlabel="distancia horizontal (m)", ylabel=r"$-\sigma_{zz}$ (kPa)", xlim=(-5, 5), ylim=(0, 130))
ax2.set_title("(b) Distribución a tres profundidades", fontsize=12)
for ax in (ax1, ax2):
    ax.spines[["top", "right"]].set_visible(False)
fig.tight_layout(w_pad=2)

if INTERACTIVO:
    plt.show()
else:
    fig.savefig(Path(__file__).with_suffix(".pdf"), bbox_inches="tight")

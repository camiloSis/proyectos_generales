"""Figura: desfase relativo de un reloj en órbita circular respecto a uno en el geoide.

    python relojes_gps.py                genera relojes_gps.pdf
    python relojes_gps.py --interactivo  abre la figura en una ventana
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

c = 299_792_458.0               # m/s
GM = 3.986004418e14             # m^3/s^2 (Ashby, ec. 13)
PHI0 = -6.9693e-10              # potencial efectivo del geoide entre c^2 (Ashby, ec. 18)
DIA_SIDERAL = 86164.09          # s


def gravedad(r):
    return -GM / (r * c**2) - PHI0


def velocidad(r):
    return -GM / (2 * r * c**2)


def radio(periodo):
    return (GM * (periodo / (2 * np.pi)) ** 2) ** (1 / 3)


r = np.linspace(6.5e6, 50e6, 800)
fig, ax = plt.subplots(figsize=(6.6, 3.9))
ax.axhline(0, color="0.35", lw=0.8)
ax.plot(r / 1e6, 1e12 * gravedad(r), color=AZUL, ls="--", lw=1.5)
ax.plot(r / 1e6, 1e12 * velocidad(r), color=ROJO, ls="-.", lw=1.5)
ax.plot(r / 1e6, 1e12 * (gravedad(r) + velocidad(r)), color="black", lw=2.2)
ax.text(38, 625, "gravitación", color=AZUL)
ax.text(38, -130, "velocidad", color=ROJO)
ax.text(14.5, 165, "efecto neto")

nulo = 1.5 * GM / (-PHI0 * c**2)
gps, geo = radio(DIA_SIDERAL / 2), radio(DIA_SIDERAL)
for x, nombre, dx, dy in ((nulo, "nulo: 9545 km", 0.2, -75), (gps, "GPS", 0.2, -85),
                          (geo, "geoestacionario", -3.5, -90)):
    y = 1e12 * (gravedad(x) + velocidad(x))
    ax.plot(x / 1e6, y, "o", color="black", ms=6)
    ax.text(x / 1e6 + dx, y + dy, nombre, fontsize=11)
ax.set(xlim=(5, 50), ylim=(-700, 750), xlabel="radio de la órbita (miles de km)",
       ylabel=r"desfase relativo $\times10^{12}$")
ax.spines[["top", "right"]].set_visible(False)
print(f"GPS: a = {gps/1e3:.0f} km, neto = {gravedad(gps)+velocidad(gps):.4e}; radio nulo = {nulo/1e3:.0f} km")

if INTERACTIVO:
    plt.show()
else:
    fig.savefig(Path(__file__).with_suffix(".pdf"), bbox_inches="tight")

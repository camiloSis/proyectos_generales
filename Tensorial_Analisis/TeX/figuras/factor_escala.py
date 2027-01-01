"""Figura: factor de escala del universo según su contenido (ecuación de Friedmann).

    python factor_escala.py                genera factor_escala.pdf
    python factor_escala.py --interactivo  abre la figura en una ventana

El tiempo se mide desde hoy en unidades de 1/H0, y a = 1 hoy.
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


def evolucion(Om, OL, t_max, paso=5e-4):
    """Integra a'' = -Om/(2a^2) + OL a con a(0) = a'(0) = 1, hacia atrás y hacia delante (RK4)."""
    f = lambda y: np.array([y[1], -Om / (2 * y[0] ** 2) + OL * y[0]])
    ramas = []
    for h, fin in ((-paso, 5.0), (paso, t_max)):
        t, y, rama = 0.0, np.array([1.0, 1.0]), [(0.0, 1.0)]
        while abs(t) < fin and y[0] > 0.02:
            k1 = f(y); k2 = f(y + h / 2 * k1); k3 = f(y + h / 2 * k2); k4 = f(y + h * k3)
            y = y + h / 6 * (k1 + 2 * k2 + 2 * k3 + k4)
            t += h
            rama.append((t, max(y[0], 0)))
        ramas.append(rama)
    return np.array(ramas[0][::-1] + ramas[1][1:])


modelos = ((0.3, 0.7, AZUL, "-", 2.4, r"$\Omega_m=0.3,\ \Omega_\Lambda=0.7$ (plano)"),
           (0.3, 0.0, VERDE, "-.", 1.7, r"$\Omega_m=0.3,\ \Omega_\Lambda=0$ (abierto)"),
           (1.0, 0.0, "0.35", "--", 1.7, r"$\Omega_m=1,\ \Omega_\Lambda=0$ (plano)"),
           (4.0, 0.0, ROJO, ":", 2.2, r"$\Omega_m=4,\ \Omega_\Lambda=0$ (cerrado)"))
fig, ax = plt.subplots(figsize=(6.8, 4.1))
for Om, OL, color, estilo, ancho, nombre in modelos:
    c = evolucion(Om, OL, 2.0)
    ax.plot(c[:, 0], c[:, 1], color=color, ls=estilo, lw=ancho, label=nombre)
    print(f"Om={Om}, OL={OL}: origen en t = {c[0, 0]:.3f}/H0")
exacto = 2 / (3 * np.sqrt(0.7)) * np.arcsinh(np.sqrt(0.7 / 0.3))
print(f"edad exacta del modelo (0.3, 0.7): {exacto:.3f}/H0 = {exacto * 977.8 / 71:.1f} miles de millones de años")
ax.plot(0, 1, "o", color="black", ms=6)
ax.text(0.06, 0.86, "hoy")
ax.set(xlim=(-1.1, 2), ylim=(0, 4), xlabel="$H_0\\,(t-t_0)$", ylabel="$a(t)/a(t_0)$")
ax.legend(frameon=False, loc="upper left", fontsize=11)
ax.spines[["top", "right"]].set_visible(False)

if INTERACTIVO:
    plt.show()
else:
    fig.savefig(Path(__file__).with_suffix(".pdf"), bbox_inches="tight")

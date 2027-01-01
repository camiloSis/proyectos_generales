"""Figura: pérdida de energía y decaimiento orbital del púlsar binario PSR B1913+16.

    python pulsar_binario.py                genera pulsar_binario.pdf
    python pulsar_binario.py --interactivo  abre la figura en una ventana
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

# Datos: Schutz, secciones 9.3 y 9.4. Masas iguales; no se representan observaciones individuales.
c = 299_792_458.0
GM_SOL = 1.32712440018e20       # m^3/s^2
M = 1.4 * GM_SOL / c**3         # masa de cada estrella, en segundos
P, e = 27907.0, 0.617           # periodo (s) y excentricidad
PUNTO_OBS = -2.4184e-12         # dP/dt observado
ANIO = 3.15576e7


def orbita(e, n=20001):
    """Potencia instantánea entre la de la órbita circular de igual periodo.

    Evalúa (1/5) dddI_ij dddI_ij con I_ij = x_i x_j sin traza, semieje y velocidad angular media 1.
    """
    E = np.linspace(-np.pi, np.pi, n)
    s, r = np.sqrt(1 - e**2), 1 - e * np.cos(E)
    x = np.array([np.cos(E) - e, s * np.sin(E), 0 * E])
    v = np.array([-np.sin(E), s * np.cos(E), 0 * E]) / r
    a = -x / r**3
    j = -v / r**3 + 3 * x * (x * v).sum(0) / r**5
    prod = lambda p, q: np.einsum("in,jn->ijn", p, q)
    I3 = prod(j, x) + 3 * prod(a, v) + 3 * prod(v, a) + prod(x, j)
    I3 -= np.eye(3)[:, :, None] * np.einsum("iin->n", I3) / 3
    return (E - e * np.sin(E)) / (2 * np.pi), (I3**2).sum((0, 1)) / 5 / (32 / 5)


def factor(e):
    return (1 + 73 / 24 * e**2 + 37 / 96 * e**4) / (1 - e**2) ** 3.5


fase, potencia = orbita(e)
medio = np.sum((potencia[1:] + potencia[:-1]) / 2 * np.diff(fase))
w = 2 * np.pi / P
L = 32 / (5 * 4 ** (1 / 3)) * (M * w) ** (10 / 3)
E0 = -(4 ** (-2 / 3)) * M ** (5 / 3) * w ** (2 / 3)
circular = 1.5 * P * L / E0
print(f"factor numérico {medio:.4f}, fórmula {factor(e):.4f}")
print(f"dP/dt: circular {circular:.3e}, excéntrica {circular*medio:.3e}, observada {PUNTO_OBS:.4e}")

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(9.2, 3.7))
ax1.semilogy(fase, potencia, color=AZUL, lw=2)
ax1.axhline(medio, color=ROJO, ls="--", lw=1.4)
ax1.axhline(1, color="0.35", ls=":", lw=1.4)
ax1.text(0.49, medio * 1.15, "promedio: 11.8", color=ROJO, ha="right")
ax1.text(0.49, 1.15, "órbita circular", color="0.25", ha="right")
ax1.set(xlabel="tiempo desde el periastro (periodos)", ylabel="potencia relativa", xlim=(-0.5, 0.5),
        title="(a) Potencia emitida en una órbita")

t = np.linspace(0, 30, 300)
desfase = lambda punto: 0.5 * punto / P * (t * ANIO) ** 2
ax2.plot(t, desfase(circular), color="0.35", ls=":", lw=1.8)
ax2.plot(t, desfase(circular * medio), color=AZUL, lw=2)
ax2.plot(t, desfase(PUNTO_OBS), color=ROJO, ls="--", lw=1.6)
ax2.text(29.5, -0.2, "predicción circular", color="0.25", va="bottom", ha="right", fontsize=11)
ax2.annotate("predicción con\nexcentricidad", (21, np.interp(21, t, desfase(circular * medio))), (24, -11),
             color=AZUL, ha="center", fontsize=11, arrowprops=dict(arrowstyle="-", color=AZUL, lw=0.8))
ax2.annotate(r"con $\dot P$ observado", (23, np.interp(23, t, desfase(PUNTO_OBS))), (11, -31),
             color=ROJO, ha="center", fontsize=11, arrowprops=dict(arrowstyle="-", color=ROJO, lw=0.8))
ax2.set(xlabel="años transcurridos", ylabel="desfase acumulado (s)", xlim=(0, 30), ylim=(-42, 2),
        title="(b) Desfase del paso por el periastro")
for ax in (ax1, ax2):
    ax.spines[["top", "right"]].set_visible(False)
    ax.title.set_fontsize(12)
fig.tight_layout(w_pad=2.5)

if INTERACTIVO:
    plt.show()
else:
    fig.savefig(Path(__file__).with_suffix(".pdf"), bbox_inches="tight")

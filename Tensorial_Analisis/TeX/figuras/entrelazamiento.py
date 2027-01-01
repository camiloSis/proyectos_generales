"""Figura: coeficientes de Schmidt y entropía de entrelazamiento en una cadena de espines.

    python entrelazamiento.py                genera entrelazamiento.pdf e imprime los resultados
    python entrelazamiento.py --interactivo  abre la figura en una ventana

Modelo de Ising con campo transversal, H = -sum Z_i Z_{i+1} - g sum X_i, con extremos libres.
El estado fundamental se halla con el método de Lanczos y se compara con un estado al azar.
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
N = 14
rng = np.random.default_rng(2027)
estados = np.arange(2**N)
z = 1 - 2 * ((estados[:, None] >> np.arange(N)) & 1)
diagonal = -np.sum(z[:, 1:] * z[:, :-1], axis=1).astype(float)


def H(v, g):
    w = diagonal * v
    for k in range(N):
        w -= g * v[estados ^ (1 << k)]
    return w


def fundamental(g, pasos=120):
    """Lanczos con reortogonalización completa."""
    q = np.ones(2**N) / 2 ** (N / 2)
    Q, a, b = [q], [], []
    for _ in range(pasos):
        w = H(Q[-1], g)
        a.append(Q[-1] @ w)
        for _ in range(2):
            w -= np.array(Q).T @ (np.array(Q) @ w)
        n = np.linalg.norm(w)
        if n < 1e-10:
            break
        b.append(n)
        Q.append(w / n)
    m = len(a)
    e, c = np.linalg.eigh(np.diag(a) + np.diag(b[:m - 1], 1) + np.diag(b[:m - 1], -1))
    return e[0], np.array(Q[:m]).T @ c[:, 0]


def exacta(g):
    """Energía por la transformación a fermiones libres."""
    return -np.linalg.svd(g * np.eye(N) + np.eye(N, k=1), compute_uv=False).sum()


def schmidt(v, l):
    return np.linalg.svd(v.reshape(2**l, -1), compute_uv=False)


def entropia(v, l):
    p = schmidt(v, l) ** 2
    p = p[p > 1e-16]
    return -np.sum(p * np.log(p))


casos = []
for g, nombre, color, m in ((1.5, "fundamental, $g=1.5$", AZUL, "o-"), (1.0, "fundamental, $g=1$", VERDE, "s-")):
    e, v = fundamental(g)
    print(f"g={g}: E={e:.10f}, exacta {exacta(g):.10f}")
    casos.append((v, nombre, color, m))
v = rng.normal(size=2**N) + 1j * rng.normal(size=2**N)
casos.append((v / np.linalg.norm(v), "estado al azar", ROJO, "^-"))

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(9.2, 3.7))
l = np.arange(1, N)
for v, nombre, color, m in casos:
    s = schmidt(v, N // 2)
    S = [entropia(v, k) for k in l]
    print(nombre, "| lambda:", s[:8], "| peso fuera de D=8:", np.sum(s[8:] ** 2), "| S:", np.round(S[:7], 3))
    ax1.semilogy(np.arange(1, s.size + 1), s, m, color=color, ms=3.5, lw=1.2, label=nombre)
    ax2.plot(l, S, m, color=color, ms=4, lw=1.4, label=nombre)
ax2.plot(l, np.minimum(l, N - l) * np.log(2), color="0.6", lw=1, ls="--")
ax2.text(2.4, 2.3, r"$\ell\,\ln 2$", color="0.4", ha="right")
ax1.set(xlim=(0, 64), ylim=(1e-10, 2), xlabel=r"$\alpha$", ylabel=r"$\lambda_\alpha$")
ax1.set_title("(a) Coeficientes de Schmidt en el centro", fontsize=12)
ax2.set(xlabel=r"tamaño del bloque, $\ell$", ylabel="$S$", ylim=(0, 6.8))
ax2.set_title("(b) Entropía de entrelazamiento", fontsize=12)
ax2.legend(frameon=False, loc="upper right", fontsize=10.5)
for ax in (ax1, ax2):
    ax.spines[["top", "right"]].set_visible(False)
fig.tight_layout(w_pad=2.5)
if INTERACTIVO:
    plt.show()
else:
    fig.savefig(Path(__file__).with_suffix(".pdf"), bbox_inches="tight")

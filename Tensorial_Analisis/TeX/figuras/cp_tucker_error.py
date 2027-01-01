"""Figura: error de CP, HOSVD truncada y HOOI, y convergencia de los mínimos cuadrados alternados.

    python cp_tucker_error.py                genera cp_tucker_error.pdf e imprime los resultados
    python cp_tucker_error.py --interactivo  abre la figura en una ventana

(a) Arreglo de 20 x 20 x 20 con elementos 1/(i + j + k).
(b) ALS sobre arreglos exactos de rango 3 cuyos factores forman un ángulo de coseno dado.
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
rng = np.random.default_rng(2027)


def matricizar(X, n):
    """Columnas ordenadas con el primer modo restante variando más deprisa."""
    return np.reshape(np.moveaxis(X, n, 0), (X.shape[n], -1), order="F")


def khatri_rao(A, B):
    return np.einsum("ir,jr->ijr", A, B).reshape(-1, A.shape[1])


def por_modos(X, M):
    return np.einsum("abc,ia,jb,kc->ijk", X, *M, optimize=True)


def cp(f):
    return np.einsum("ir,jr,kr->ijk", *f, optimize=True)


def als(X, f, iteraciones):
    """Devuelve los factores y el error relativo tras cada iteración."""
    f, e, norma = list(f), [], np.linalg.norm(X)
    U = [matricizar(X, n) for n in range(3)]
    for _ in range(iteraciones):
        for n in range(3):
            p, q = [f[m] for m in range(3) if m != n]
            V = (p.T @ p) * (q.T @ q)
            f[n] = U[n] @ khatri_rao(q, p) @ np.linalg.pinv(V, rcond=1e-14)
        for n in (0, 1):  # se igualan las normas: la escala pasa al último factor
            s = np.linalg.norm(f[n], axis=0)
            f[n], f[2] = f[n] / s, f[2] * s
        e.append(np.linalg.norm(X - cp(f)) / norma)
    return f, np.array(e)


def hosvd(X, r):
    M = [np.linalg.svd(matricizar(X, n), full_matrices=False)[0][:, :r[n]] for n in range(3)]
    return por_modos(X, [m.T for m in M]), M


def hooi(X, r, iteraciones=100):
    _, M = hosvd(X, r)
    for _ in range(iteraciones):
        for n in range(3):
            Y = por_modos(X, [np.eye(X.shape[m]) if m == n else M[m].T for m in range(3)])
            M[n] = np.linalg.svd(matricizar(Y, n), full_matrices=False)[0][:, :r[n]]
    return por_modos(X, [m.T for m in M]), M


def error(X, G, M):
    return np.linalg.norm(X - por_modos(G, M)) / np.linalg.norm(X)


I = 20
i = np.arange(1, I + 1)
X = 1.0 / (i[:, None, None] + i[None, :, None] + i[None, None, :])
S = np.linalg.svd(matricizar(X, 0), compute_uv=False)
print("valores singulares por modo:", S[:6] / S[0])



def cp_exponenciales(R, pasos=60):
    """CP de la forma 1/s = sum_r w_r exp(-t_r s), con s = i + j + k; es explícitamente de rango R.

    Solo depende de s, de modo que se ajusta con Gauss-Newton amortiguado en los 3I - 2 valores de s.
    """
    s = np.arange(3, 3 * I + 1)
    veces = np.zeros(3 * I + 1)
    np.add.at(veces, (i[:, None, None] + i[None, :, None] + i[None, None, :]).ravel(), 1)
    p = np.sqrt(veces[3:])

    def residuo(u):
        M = p[:, None] * np.exp(-np.exp(u) * s[:, None])
        w = np.linalg.lstsq(M, p / s, rcond=None)[0]
        return M @ w - p / s, w

    u = np.log(np.geomspace(0.03, 1.0, R)) if R > 1 else np.array([np.log(0.05)])
    f, mu = residuo(u)[0], 1e-3
    for _ in range(pasos):
        J = np.array([(residuo(u + 1e-6 * e)[0] - f) / 1e-6 for e in np.eye(R)]).T
        d = np.linalg.solve(J.T @ J + mu * np.diag(np.diag(J.T @ J)), -J.T @ f)
        g = residuo(u + d)[0]
        if g @ g < f @ f:
            u, f, mu = u + d, g, mu / 5
        else:
            mu *= 5
    t, w = np.exp(u), residuo(u)[1]
    E = np.exp(-np.outer(i, t))
    return np.linalg.norm(X - cp([E * w, E, E])) / np.linalg.norm(X)


rangos = range(1, 6)
tabla = []
for r in rangos:
    G, M = hosvd(X, (r,) * 3)
    cota = np.sqrt(3 * np.sum(S[r:] ** 2)) / np.linalg.norm(X)
    e_h, e_o = error(X, G, M), error(X, *hooi(X, (r,) * 3))
    e_c = min(als(X, [rng.random((I, r)) for _ in range(3)], 3000)[1][-1] for _ in range(4))
    tabla.append((r, r**3 + 3 * I * r, e_h, e_o, cota, 3 * I * r, e_c, cp_exponenciales(r)))
    print("r=%d  Tucker: %d par.  HOSVD %.3e  HOOI %.3e  cota %.3e | CP: %d par.  ALS %.3e  exp. %.3e" % tabla[-1])
tabla = np.array(tabla)


def factores(coseno, n=10, R=3):
    """Columnas unitarias con el mismo coseno entre cada dos."""
    Q = [np.linalg.qr(rng.normal(size=(n, R)))[0] for _ in range(3)]
    L = np.linalg.cholesky((1 - coseno) * np.eye(R) + coseno)
    return [q @ L.T for q in Q]


ITER = 2000
inicio = [rng.normal(size=(10, 3)) for _ in range(3)]
curvas = {c: als(cp(factores(c)), inicio, ITER)[1] for c in (0.0, 0.7, 0.9)}
for c, e in curvas.items():
    print(f"coseno {c}: iteraciones hasta 1e-6:", int(np.argmax(e < 1e-6)) + 1 if (e < 1e-6).any() else "no llega")

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(9.2, 3.7))
ax1.semilogy(tabla[:, 1], tabla[:, 2], "o--", color=AZUL, mfc="white", label="HOSVD truncada")
ax1.semilogy(tabla[:, 1], tabla[:, 3], "s-", color=AZUL, ms=4, label="Tucker, HOOI")
ax1.semilogy(tabla[:, 5], tabla[:, 6], "^-", color=ROJO, label="CP, ALS")
ax1.semilogy(tabla[:, 5], tabla[:, 7], "v:", color=ROJO, mfc="white", label="CP, exponenciales")
ax1.set(xlabel="número de parámetros", ylabel="error relativo")
ax1.set_title(r"(a) $x_{ijk}=1/(i+j+k)$", fontsize=12)
ax1.legend(frameon=False)
for (c, e), color, ls in zip(curvas.items(), (VERDE, AZUL, ROJO), ("-.", "--", "-")):
    ax2.loglog(np.arange(1, ITER + 1), np.maximum(e, 1e-12), ls, color=color)
ax2.set(xlabel="iteración", ylabel="error relativo", ylim=(1e-9, 2))
ax2.set_title("(b) Convergencia de ALS", fontsize=12)
for c, x, y, color in ((0.0, 6.5, 1e-7, VERDE), (0.7, 190, 1e-8, AZUL), (0.9, 110, 3e-2, ROJO)):
    ax2.text(x, y, f"coseno {c:.1f}", color=color)
for ax in (ax1, ax2):
    ax.spines[["top", "right"]].set_visible(False)
fig.tight_layout(w_pad=2.5)
if INTERACTIVO:
    plt.show()
else:
    fig.savefig(Path(__file__).with_suffix(".pdf"), bbox_inches="tight")

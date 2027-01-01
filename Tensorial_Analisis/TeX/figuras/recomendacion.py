"""Figura: recuperación de un arreglo usuario x producto x mes con CP y datos faltantes.

    python recomendacion.py                genera recomendacion.pdf e imprime los resultados
    python recomendacion.py --interactivo  abre la figura en una ventana

Los datos son sintéticos: un arreglo de rango 3 conocido, con ruido, del que se observa el 10 %.
"""
import sys
from itertools import permutations
from pathlib import Path

import matplotlib

INTERACTIVO = "--interactivo" in sys.argv
if not INTERACTIVO:
    matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

plt.rcParams.update({"mathtext.fontset": "cm", "font.family": "STIXGeneral", "font.size": 12})
AZUL, ROJO, VERDE = "#1f4e79", "#b03a2e", "#4a7c3a"

SEMILLA, FORMA, RUIDO, FRACCION, LAMBDA = 2027, (60, 40, 12), 0.2, 0.10, 0.1
rng = np.random.default_rng(SEMILLA)


def componer(f):
    return np.einsum("ir,jr,kr->ijk", *f)


def als(X, W, R, rng, inicios=8, iteraciones=300):
    """CP de rango R ajustada solo a los elementos con W = 1, con penalización LAMBDA.

    Devuelve el mejor de varios inicios aleatorios según la función objetivo.
    """
    mejor = (np.inf, None)
    for _ in range(inicios):
        f = [rng.normal(size=(n, R)) for n in X.shape]
        for _ in range(iteraciones):
            for m in range(3):
                p, q = [f[n] for n in range(3) if n != m]
                H = np.einsum("jr,kr->jkr", p, q).reshape(-1, R)
                w = np.moveaxis(W, m, 0).reshape(X.shape[m], -1)
                x = np.moveaxis(X, m, 0).reshape(X.shape[m], -1)
                A = np.einsum("in,nr,ns->irs", w, H, H, optimize=True) + LAMBDA * np.eye(R)
                f[m] = np.linalg.solve(A, ((w * x) @ H)[:, :, None])[:, :, 0]
        J = np.sum(W * (X - componer(f)) ** 2) + LAMBDA * sum(np.sum(g**2) for g in f)
        if J < mejor[0]:
            mejor = (J, f)
    return mejor[1]


def ecm(X, Y, W):
    """Raíz del error cuadrático medio en los elementos con W = 1."""
    return np.sqrt(np.sum(W * (X - Y) ** 2) / np.sum(W))


# Factores verdaderos: afinidades positivas y tres perfiles mensuales
mes = np.arange(FORMA[2])
A = rng.gamma(0.8, 1.0, (FORMA[0], 3))
B = rng.gamma(0.8, 1.0, (FORMA[1], 3))
C = np.column_stack([np.ones(12), 1 + 0.9 * np.cos(2 * np.pi * mes / 12), 0.2 + 1.6 * mes / 11])
verdad = componer([A, B, C])
A /= verdad.std()
verdad /= verdad.std()
X = verdad + RUIDO * rng.normal(size=FORMA)

# Reparto de los elementos: 8 % ajuste, 2 % validación, 90 % no observado
u = rng.permutation(X.size).reshape(FORMA) / X.size
ajuste, validacion, oculto = [m.astype(float) for m in
                              (u < 0.8 * FRACCION, (u >= 0.8 * FRACCION) & (u < FRACCION), u >= FRACCION)]
print(f"elementos: {X.size}; ajuste {ajuste.sum():.0f}, validación {validacion.sum():.0f}, ocultos {oculto.sum():.0f}")

rangos = range(1, 8)
modelos = {R: als(X, ajuste, R, rng) for R in rangos}
e_aj = [ecm(X, componer(modelos[R]), ajuste) for R in rangos]
e_val = [ecm(X, componer(modelos[R]), validacion) for R in rangos]
e_ocu = [ecm(X, componer(modelos[R]), oculto) for R in rangos]
for R, *e in zip(rangos, e_aj, e_val, e_ocu):
    print(f"R={R}  ajuste {e[0]:.3f}  validación {e[1]:.3f}  ocultos {e[2]:.3f}")
elegido = rangos[int(np.argmin(e_val))]
print("rango elegido por validación:", elegido)

# Alternativas sin estructura de tercer orden; el rango se elige igual, por validación
media = np.full(FORMA, np.sum(ajuste * X) / ajuste.sum())
print(f"media global: ocultos {ecm(X, media, oculto):.3f}")
plano = lambda T: T.reshape(FORMA[0], -1, 1)
def matriz_sin_mes(R):
    n = ajuste.sum(2)
    f = als((np.sum(ajuste * X, 2) / np.maximum(n, 1))[:, :, None], n[:, :, None], R, rng)
    return np.repeat(componer(f), FORMA[2], axis=2)
def matriz_desplegada(R):
    return componer(als(plano(X), plano(ajuste), R, rng, inicios=4)).reshape(FORMA)
for nombre, metodo in (("matriz usuario x producto", matriz_sin_mes), ("matriz usuario x (producto, mes)", matriz_desplegada)):
    Y = {R: metodo(R) for R in range(1, 6)}
    R = min(Y, key=lambda r: ecm(X, Y[r], validacion))
    print(f"{nombre}: R={R}, ocultos {ecm(X, Y[R], oculto):.3f}")

# Comparación con los factores verdaderos, salvo orden y escala
norm = lambda M: M / np.linalg.norm(M, axis=0)
cos = [norm(T).T @ norm(E) for T, E in zip((A, B, C), modelos[3])]
orden = max(permutations(range(3)), key=lambda p: sum(abs(np.prod([c[r, p[r]] for c in cos])) for r in range(3)))
for nombre, c in zip(("usuarios", "productos", "meses"), cos):
    print("coseno", nombre, np.round([abs(c[r, orden[r]]) for r in range(3)], 3))

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(9.2, 3.8))
ax1.axhline(RUIDO, color="0.35", ls=":", lw=1.3)
ax1.plot(rangos, e_aj, "s--", color=AZUL, lw=1.6, ms=5, label="ajuste")
ax1.plot(rangos, e_val, "o-", color=ROJO, lw=2, ms=6, label="validación")
ax1.text(7, RUIDO + 0.012, "ruido", color="0.25", ha="right")
ax1.set(xlabel="rango $R$", ylabel="error", ylim=(0, None))
ax1.set_title("(a) Error según el rango", fontsize=12)
ax1.legend(frameon=False)
for r, (color, nombre) in enumerate(((AZUL, "constante"), (ROJO, "estacional"), (VERDE, "creciente"))):
    est = norm(modelos[3][2])[:, orden[r]]
    est = est * np.sign(est @ C[:, r])
    ax2.plot(mes + 1, norm(C)[:, r], color=color, lw=1.8)
    ax2.plot(mes + 1, est, "o", color=color, ms=5.5, mfc="white", mew=1.5)
ax2.plot([], [], color="0.3", lw=1.8, label="verdadero")
ax2.plot([], [], "o", color="0.3", mfc="white", mew=1.5, label="estimado")
ax2.set(xlabel="mes", ylabel="perfil normalizado", xticks=range(1, 13), ylim=(-0.05, 0.72))
ax2.set_title("(b) Perfiles mensuales, $R=3$", fontsize=12)
ax2.legend(frameon=False, loc="upper center", ncol=2)
for ax in (ax1, ax2):
    ax.spines[["top", "right"]].set_visible(False)
fig.tight_layout(w_pad=2.5)

if INTERACTIVO:
    plt.show()
else:
    fig.savefig(Path(__file__).with_suffix(".pdf"), bbox_inches="tight")

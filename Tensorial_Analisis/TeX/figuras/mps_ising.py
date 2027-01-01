"""Tabla del anexo F: estado fundamental de una cadena con un MPS y evolución en tiempo imaginario.

    python mps_ising.py        imprime energía y error para varias dimensiones de enlace

Modelo H = -sum Z_i Z_{i+1} - g sum X_i con N = 50 espines y extremos libres. El MPS se mantiene en
forma canónica respecto al enlace que se actualiza, de modo que truncar los valores singulares es óptimo.
La energía de referencia es exacta (transformación a fermiones libres).
"""
import sys
import numpy as np

N = 50
X, Z, I2 = np.array([[0, 1], [1, 0.0]]), np.diag([1, -1.0]), np.eye(2)


def terminos(g):
    """Hamiltonianos de dos espines; el campo se reparte entre los enlaces."""
    h = []
    for k in range(N - 1):
        a, b = (1.0 if k == 0 else 0.5), (1.0 if k == N - 2 else 0.5)
        h.append(-np.kron(Z, Z) - g * (a * np.kron(X, I2) + b * np.kron(I2, X)))
    return h


def puerta(h, t):
    w, V = np.linalg.eigh(h)
    return ((V * np.exp(-t * w)) @ V.T).reshape(2, 2, 2, 2)


def barrido(A, gs, D, derecha):
    """Aplica las puertas de un extremo a otro; el centro ortogonal se desplaza con ellas."""
    for k in (range(N - 1) if derecha else range(N - 2, -1, -1)):
        T = np.einsum("aib,bjc,ijkl->aklc", A[k], A[k + 1], gs[k], optimize=True)
        a, _, _, c = T.shape
        U, s, V = np.linalg.svd(T.reshape(2 * a, 2 * c), full_matrices=False)
        m = min(D, int(np.sum(s > 1e-13 * s[0])))
        s = s[:m] / np.linalg.norm(s[:m])
        U, V = U[:, :m], V[:m]
        if derecha:
            V = s[:, None] * V
        else:
            U = U * s
        A[k], A[k + 1] = U.reshape(a, 2, m), V.reshape(m, 2, c)


def energia(A, hs):
    """Valor esperado exacto: se contrae la red de izquierda a derecha."""
    L, E = np.ones((1, 1)), np.zeros((1, 1))
    previo = None
    for k in range(N):
        if k:
            T = np.einsum("aib,bjc->aijc", A[k - 1], A[k])
            hT = np.einsum("aijc,ijkl->aklc", T, hs[k - 1].reshape(2, 2, 2, 2), optimize=True)
            nuevo = np.einsum("ab,aijc,bijd->cd", previo, hT, T, optimize=True)
        else:
            nuevo = 0
        previo = L
        E = np.einsum("ab,aic,bid->cd", E, A[k], A[k], optimize=True) + nuevo
        L = np.einsum("ab,aic,bid->cd", L, A[k], A[k], optimize=True)
    return E[0, 0] / L[0, 0]


def exacta(g):
    return -np.linalg.svd(g * np.eye(N) + np.eye(N, k=1), compute_uv=False).sum()


for g in [float(x) for x in sys.argv[1:]] or [1.5, 1.0]:
    hs, E0 = terminos(g), exacta(g)
    print(f"g = {g}: energía exacta {E0:.6f}")
    for D in (1, 2, 4, 8):
        mejor = None
        # dos inicios, simétrico e inclinado: por el principio variacional se conserva la menor energía
        for inicio in ((2**-0.5, 2**-0.5), (0.8, 0.6)):
            A = [np.array(inicio).reshape(1, 2, 1) for _ in range(N)]
            for t, pasos in ((0.1, 100), (0.03, 150), (0.01, 200), (0.003, 300)):
                gs = [puerta(h, t) for h in hs]
                for _ in range(pasos):  # barrido de ida y vuelta: error de segundo orden en t
                    barrido(A, gs, D, True)
                    barrido(A, gs, D, False)
            E = energia(A, hs)
            if mejor is None or E < mejor[0]:
                mejor = (E, sum(a.size for a in A))
        E, n = mejor
        print(f"  D={D}: parámetros {n:5d}  E={E:.6f}  error relativo {(E - E0) / abs(E0):.1e}", flush=True)

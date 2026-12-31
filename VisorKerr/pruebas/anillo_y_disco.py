#!/usr/bin/env python3
"""Comprueba el paso por el anillo (giro mayor que 1) y las órbitas y cruces del disco.

    python3 pruebas/anillo_y_disco.py           # todo
    python3 pruebas/anillo_y_disco.py disco     # solo una parte: disco, retorno, alta o baja
"""
import sys

import numpy as np

import kerr_numpy as kn
from kerr_numpy import ANILLO, ESCAPA, SIN_PASOS

fallos = 0


def ver(que, bien, detalle):
    global fallos
    fallos += not bien
    print(f"  {'bien ' if bien else 'FALLO'} {que}: {detalle}")


def carter(a, x, p, pt, lado):
    """La cuarta cantidad que se conserva en Kerr. El integrador no la conoce, y depende del signo
    de r: si el paso al otro lado estuviera mal, saltaría."""
    r, _, k, _ = kn.campo(a, 0.0, x, lado)
    coseno = k[:, 2]
    seno = np.sqrt(np.maximum(1 - coseno**2, 1e-12))
    p_theta = coseno / seno * (x[:, 0] * p[:, 0] + x[:, 1] * p[:, 1]) - r * seno * p[:, 2]
    return p_theta**2 + (a * pt * seno + kn.momento_angular(x, p) / seno) ** 2


def sin_retorno():
    print("Radio sin retorno: capturar ahí o junto al horizonte debe dar lo mismo")
    for a, esperado in ((0.0, 3.0), (0.6, 2.189), (0.9, 1.558)):
        ver(f"a = {a}", abs(kn.radio_sin_retorno(a, 0) - esperado) < 1e-3, f"{kn.radio_sin_retorno(a, 0):.4f}")
    kn.F = np.float64
    azar = np.random.default_rng(3)
    for a, q, distancia in ((0.9, 0.0, 30), (0.998, 0.0, 30), (0.5, 0.8, 30), (0.9, 0.0, 1.77), (0.9, 0.0, 2.5), (0.998, 0.0, 1.5)):
        if distancia > 10:
            x, p, pt = kn.camara_elevada(a, q, distancia, 0.3, 0.3, 25)
        else:
            # Cerca, y hasta por debajo de ese radio, con rayos en todas direcciones.
            d = azar.normal(size=(600, 3))
            d /= np.linalg.norm(d, axis=1, keepdims=True)
            x = np.tile(distancia * np.array([0, -np.cos(0.3), np.sin(0.3)]), (len(d), 1))
            p, pt = kn.rayo_de_camara(a, q, x, d)
        con, sin = (kn.trazar(a, q, x, p, pt, 0.1, corte=corte) for corte in (True, False))
        # Los que se quedan sin pasos se pintan de negro, igual que los capturados.
        distintos = np.sum((con.estado == ESCAPA) != (sin.estado == ESCAPA))
        ver(f"a = {a}, Q = {q}, cámara a {distancia}", distintos == 0,
            f"{distintos} distintos de {len(x)}; escapan {np.sum(con.estado == ESCAPA)}, sin pasos {np.sum(con.estado == SIN_PASOS)} (antes {np.sum(sin.estado == SIN_PASOS)})")


def gradiente():
    print("Gradiente: fórmula exacta contra diferencias finitas de H, en 64 bits")
    kn.F = np.float64
    azar = np.random.default_rng(1)
    for a, q in ((0.9, 0.0), (0.5, 0.8), (1.183, 0.0)):
        n = 2000
        x, p = azar.uniform(-4, 4, (n, 3)), azar.normal(size=(n, 3))
        pt, lado = np.ones(n), azar.choice([-1.0, 1.0], n)
        # Lejos del anillo y del plano, donde las diferencias finitas sí son de fiar.
        bien = (kn.distancia_al_anillo(a, x) > 0.3) & (np.abs(x[:, 2]) > 0.05)
        x, p, pt, lado = x[bien], p[bien], pt[bien], lado[bien]
        _, dp = kn.derivar(a, q, x, lado, x, p, pt)
        aprox = np.empty_like(p)
        for i in range(3):
            e = np.zeros(3)
            e[i] = 1e-5
            aprox[:, i] = -(kn.hamiltoniano(a, q, x + e, p, pt, lado) - kn.hamiltoniano(a, q, x - e, p, pt, lado)) / 2e-5
        error = np.linalg.norm(dp - aprox, axis=1) / (1 + np.linalg.norm(dp, axis=1))
        ver(f"a = {a}, Q = {q}", error.max() < 1e-5, f"{len(x)} puntos, diferencia máxima {error.max():.1e}")


def desnuda(altura, apertura):
    a, h0 = 1.183, 0.2
    print(f"Singularidad desnuda: a = {a}, cámara a {np.degrees(altura):.0f} grados sobre el plano")
    kn.F = np.float64
    x, p, pt = kn.camara_elevada(a, 0.0, 30.0, altura, apertura, 41)
    fino = kn.trazar(a, 0.0, x, p, pt, h0 / 4)
    h = np.abs(kn.hamiltoniano(a, 0.0, fino.x, fino.p, pt, fino.lado))[fino.estado == ESCAPA]
    k0, k1 = carter(a, x, p, pt, np.ones(len(x))), carter(a, fino.x, fino.p, pt, fino.lado)
    otro = (fino.lado < 0) & (fino.estado == ESCAPA)
    ver("referencia de 64 bits: H", np.percentile(h, 99) < 1e-3, f"p99 {np.percentile(h, 99):.1e}, máximo {h.max():.1e}")
    if otro.any():
        ver("constante de Carter tras cruzar", np.abs(k1 - k0)[otro].max() < 0.02, f"{otro.sum()} rayos, cambio máximo {np.abs(k1 - k0)[otro].max():.1e} en valores de hasta {k0[otro].max():.1f}")

    kn.F = np.float32
    x, p, pt = kn.camara_elevada(a, 0.0, 30.0, altura, apertura, 41)
    res = kn.trazar(a, 0.0, x, p, pt, h0)
    sale = res.estado == ESCAPA
    h = np.abs(kn.hamiltoniano(a, 0.0, res.x, res.p, pt, res.lado))[sale]
    print(f"        como en el shader: H mediana {np.median(h):.1e}, p99 {np.percentile(h, 99):.1e}, máximo {h.max():.1e}; "
          f"{100 * np.mean(h > 1e-3):.0f} % pasa de 1e-3; pasos: mediana {np.median(res.pasos):.0f}, máximo {res.pasos.max()}")
    ambos = sale & (fino.estado == ESCAPA)
    angulo = np.degrees(np.arccos(np.clip(np.sum(res.direccion * fino.direccion, axis=1)[ambos], -1, 1)))
    ver("mismo lado que con pasos cortos", np.mean(res.lado[ambos] == fino.lado[ambos]) > 0.99, f"{100 * np.mean(res.lado[ambos] == fino.lado[ambos]):.1f} %; al otro lado, {np.sum(res.lado[sale] < 0)}")
    ver("misma dirección en el cielo", np.percentile(angulo, 90) < 1, f"diferencia mediana {np.median(angulo):.3f} grados, p90 {np.percentile(angulo, 90):.2f}")
    perdidos = np.sum(res.estado == ANILLO) + np.sum(res.estado == SIN_PASOS)
    ver("pocos rayos perdidos", perdidos < 0.03 * len(x), f"{np.sum(res.estado == ANILLO)} en el anillo y {np.sum(res.estado == SIN_PASOS)} sin pasos, de {len(x)}")


def disco():
    print("Disco")
    for a, esperado in ((0.0, 6.0), (0.6, 3.829), (0.9, 2.321)):
        ver(f"ISCO con a = {a}", abs(kn.radio_isco(a) - esperado) < 1e-3, f"{kn.radio_isco(a):.3f}")
    kn.F = np.float32
    for a in (0.0, 0.9):
        # Un rayo sin L_z y con p_t = 1 deja solo el atraso del reloj del gas, que tiene fórmula exacta.
        r = np.linspace(kn.radio_isco(a), 20, 50)
        x = np.stack([np.sqrt(r * r + a * a), 0 * r, 0 * r], axis=1).astype(np.float32)
        g = kn.corrimiento(a, x, np.zeros_like(x), np.ones(50, dtype=np.float32), x)
        exacto = np.sqrt(1 - 3 / r + 2 * a / r**1.5) / (1 + a / r**1.5)
        ver(f"reloj del gas con a = {a}", np.abs(g / exacto - 1).max() < 1e-4, f"error máximo {np.abs(g / exacto - 1).max():.1e}")
    a = 0.9
    puntos = {}
    for F, h0 in ((np.float32, 0.2), (np.float64, 0.05)):
        kn.F = F
        x, p, pt = kn.camara_elevada(a, 0.0, 30.0, 0.17, 0.35, 41)
        res = kn.trazar(a, 0.0, x, p, pt, h0)
        r = kn.radio(a, res.cruce[:, 0])
        en_disco = (res.cruces > 0) & (r > kn.radio_isco(a)) & (r < 14)
        puntos[h0] = (res.cruce[:, 0], en_disco)
        if h0 == 0.2:
            g = kn.corrimiento(a, x, p, pt, res.cruce[:, 0])
            izquierda, derecha = g[en_disco & (res.cruce[:, 0, 0] < -3)], g[en_disco & (res.cruce[:, 0, 0] > 3)]
            ver("se acerca por la izquierda", np.median(izquierda) > 1 > np.median(derecha), f"g mediano {np.median(izquierda):.2f} a la izquierda y {np.median(derecha):.2f} a la derecha")
    ambos = puntos[0.2][1] & puntos[0.05][1]
    error = np.linalg.norm(puntos[0.2][0] - puntos[0.05][0], axis=1)[ambos]
    ver("punto de cruce", np.percentile(error, 99) < 0.02, f"{ambos.sum()} rayos, error mediano {np.median(error):.1e}, p99 {np.percentile(error, 99):.1e}")


if __name__ == "__main__":
    np.seterr(all="ignore")
    parte = sys.argv[1] if len(sys.argv) > 1 else "todo"
    if parte in ("todo", "disco"):
        gradiente()
        disco()
    if parte in ("todo", "retorno"):
        sin_retorno()
    if parte in ("todo", "alta"):
        desnuda(1.4, 0.12)
    if parte in ("todo", "baja"):
        desnuda(0.17, 0.26)
    print("Todo bien" if fallos == 0 else f"{fallos} fallos")
    sys.exit(1 if fallos else 0)

#!/usr/bin/env python3
"""Compara el borde de la sombra con la teoría, en el plano ecuatorial.

    python3 pruebas/sombra.py            # calidad normal (h0 = 0.2)
    python3 pruebas/sombra.py --h0 0.1
"""
import argparse
import sys

import numpy as np

from kerr_numpy import CAPTURADO, ESCAPA, SIN_PASOS, camara, hamiltoniano, momento_angular, trazar


def main():
    opciones = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    opciones.add_argument("--h0", type=float, default=0.2)
    opciones.add_argument("--distancia", type=float, default=30.0)
    opciones.add_argument("--rayos", type=int, default=4001)
    op = opciones.parse_args()
    fallos = 0

    def ver(que, bien, detalle):
        nonlocal fallos
        fallos += not bien
        print(f"  {'bien ' if bien else 'FALLO'} {que}: {detalle}")

    print(f"h0 = {op.h0}, cámara a {op.distancia}, {op.rayos} rayos")
    for a in (0.0, 0.6, 0.9):
        print(f"a = {a}")
        mas = 6 * np.cos(np.arccos(-a) / 3) - a
        menos = -(6 * np.cos(np.arccos(a) / 3) + a)
        x, p, pt = camara(a, 0.0, op.distancia, np.linspace(-0.35, 0.35, op.rayos))
        b = momento_angular(x, p) / -pt
        unos = np.ones(len(x), dtype=np.float32)
        ver("H al salir", np.abs(hamiltoniano(a, 0.0, x, p, pt, unos)).max() < 1e-5, f"{np.abs(hamiltoniano(a, 0.0, x, p, pt, unos)).max():.1e}")
        res = trazar(a, 0.0, x, p, pt, op.h0)
        estado, pasos = res.estado, res.pasos
        ancho = np.abs(np.diff(b)).max()
        capturados = b[estado == CAPTURADO]
        for nombre, medido, teoria in (("b-", capturados.min(), menos), ("b+", capturados.max(), mas)):
            tolerancia = 0.005 * abs(teoria) + ancho
            ver(nombre, abs(medido - teoria) <= tolerancia, f"medido {medido:.4f}, teoría {teoria:.4f}, error {100 * abs(medido / teoria - 1):.3f} %")
        dentro = (b > capturados.min()) & (b < capturados.max())
        ver("sombra sin huecos", np.all(estado[dentro] == CAPTURADO), f"{np.sum(estado[dentro] != CAPTURADO)} rayos distintos dentro")
        h = np.abs(hamiltoniano(a, 0.0, res.x, res.p, pt, res.lado))[estado == ESCAPA]
        ver("H al escapar", h.max() < 1e-3, f"máximo {h.max():.1e}, mediana {np.median(h):.1e}")
        ver("rayos sin pasos", np.sum(estado == SIN_PASOS) <= 2, f"{np.sum(estado == SIN_PASOS)}; pasos: mediana {np.median(pasos):.0f}, máximo {pasos[estado != SIN_PASOS].max()}")

    print("Con carga: a = 0, Q = 0.7")
    # Sin giro hay fórmula exacta: la órbita de la luz está en r y de ahí sale b.
    q = 0.7
    r = (3 + np.sqrt(9 - 8 * q * q)) / 2
    teoria = r * r / np.sqrt(r * r - 2 * r + q * q)
    x, p, pt = camara(0.0, q, op.distancia, np.linspace(-0.35, 0.35, op.rayos))
    b = momento_angular(x, p) / -pt
    estado = trazar(0.0, q, x, p, pt, op.h0).estado
    medido = b[estado == CAPTURADO].max()
    ver("b", abs(medido - teoria) <= 0.005 * teoria + np.abs(np.diff(b)).max(), f"medido {medido:.4f}, teoría {teoria:.4f}, error {100 * abs(medido / teoria - 1):.3f} %")

    print("Fuera del plano, a = 0.9")
    x, p, pt = camara(0.9, 0.0, op.distancia, np.linspace(-0.35, 0.35, 801), 0.08)
    res = trazar(0.9, 0.0, x, p, pt, op.h0)
    h = np.abs(hamiltoniano(0.9, 0.0, res.x, res.p, pt, res.lado))[res.estado == ESCAPA]
    ver("H al escapar", h.max() < 1e-3, f"máximo {h.max():.1e}")
    x, p, pt = camara(0.9, 0.0, op.distancia, np.linspace(-0.35, 0.35, 801), 0.0)
    lz = momento_angular(x, p)
    res = trazar(0.9, 0.0, x, p, pt, op.h0)
    deriva = np.abs(momento_angular(res.x, res.p) - lz)[res.estado == ESCAPA]
    ver("se conserva L_z", deriva.max() < 0.02, f"deriva máxima {deriva.max():.1e}")

    print("Orientación del cielo: a = 0, cámara a 1000, lejos del agujero")
    angulos = np.array([-0.3, -0.1, 0.1, 0.3])
    x, p, pt = camara(0.0, 0.0, 1000.0, angulos)
    direccion = trazar(0.0, 0.0, x, p, pt, op.h0).direccion
    visto = np.arctan2(direccion[:, 0], direccion[:, 1])
    # La luz se dobla hacia el agujero unos 4/b radianes: la dirección debe cambiar poco y no invertirse.
    ver("sin invertir", np.all(np.abs(visto - angulos) < 0.06), f"mira a {angulos}, ve {np.round(visto, 3)}")

    print("Todo bien" if fallos == 0 else f"{fallos} fallos")
    return fallos


if __name__ == "__main__":
    sys.exit(1 if main() else 0)

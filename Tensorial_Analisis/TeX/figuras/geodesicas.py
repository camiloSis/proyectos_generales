"""Figura: geodésicas en superficies de curvatura positiva, nula y negativa.

    python geodesicas.py   genera geodesicas.pdf

Las curvas se obtienen integrando la ecuación de las geodésicas en una
superficie de revolución (rho(u) cos f, rho(u) sen f, z(u)), con métrica
(rho'^2 + z'^2) du^2 + rho^2 df^2.
"""
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

plt.rcParams.update({"mathtext.fontset": "cm", "font.family": "STIXGeneral", "font.size": 12})
AZUL, ROJO = "#1f4e79", "#b03a2e"

# nombre: (rho, rho', E, E', z, límite de u); E = rho'^2 + z'^2
SUPERFICIES = {
    "Esfera, $K>0$": (np.cos, lambda u: -np.sin(u), lambda u: 1.0, lambda u: 0.0, np.sin, 1.5),
    "Cilindro, $K=0$": (lambda u: 0 * u + 0.7, lambda u: 0.0, lambda u: 1.0, lambda u: 0.0, lambda u: u, 0.85),
    "Catenoide, $K<0$": (lambda u: 0.5 * np.cosh(u / 0.5), lambda u: np.sinh(u / 0.5),
                         lambda u: np.cosh(u / 0.5) ** 2,
                         lambda u: 2 * np.cosh(u / 0.5) * np.sinh(u / 0.5) / 0.5, lambda u: u, 0.65),
}


def geodesica(sup, f0, angulo, h=0.005):
    """Integra (RK4) desde u=0; `angulo` se mide desde el meridiano. Devuelve u(s), f(s)."""
    rho, drho, E, dE, _, lim = sup

    def campo(y):
        u, _, du, df = y
        return np.array([du, df,
                         (-0.5 * dE(u) * du**2 + rho(u) * drho(u) * df**2) / E(u),
                         -2 * drho(u) / rho(u) * du * df])

    y = np.array([0.0, f0, np.cos(angulo) / np.sqrt(E(0.0)), np.sin(angulo) / rho(0.0)])
    puntos = [y]
    while abs(y[0]) < lim and len(puntos) < 2500:
        k1 = campo(y); k2 = campo(y + h / 2 * k1); k3 = campo(y + h / 2 * k2); k4 = campo(y + h * k3)
        y = y + h / 6 * (k1 + 2 * k2 + 2 * k3 + k4)
        puntos.append(y)
    return np.array(puntos).T[:2]


def punto(sup, u, f):
    rho, z = sup[0], sup[4]
    return rho(u) * np.cos(f), rho(u) * np.sin(f), z(u)


def main():
    fig = plt.figure(figsize=(8.2, 3.3))
    elev, azim = 14, 0
    vista = np.array([np.cos(np.radians(elev)), 0, np.sin(np.radians(elev))])
    for k, (nombre, sup) in enumerate(SUPERFICIES.items()):
        ax = fig.add_subplot(1, 3, k + 1, projection="3d", computed_zorder=False)
        lim = np.pi / 2 if k == 0 else sup[5]
        U, F = np.meshgrid(np.linspace(-lim, lim, 40), np.linspace(0, 2 * np.pi, 61))
        ax.plot_surface(*punto(sup, U, F), color="#e9edf2", edgecolor="#c9cfd6", lw=0.25,
                        rstride=3, cstride=3, shade=False, zorder=1)
        f = np.linspace(-np.pi / 2, np.pi / 2, 80)
        ax.plot(*punto(sup, 0 * f, f), color="#777777", lw=1, ls="--", zorder=3)
        for f0 in (-0.45, 0.0, 0.45):
            ax.plot(*punto(sup, *geodesica(sup, f0, 0.0)), color=AZUL, lw=2, zorder=4)
        u, f = geodesica(sup, -1.0, np.radians(60))
        X = np.array(punto(sup, u, f))
        # solo la parte que mira al observador
        normal = np.array([np.cos(f), np.sin(f), -np.array([sup[1](a) for a in u])
                           / np.array([np.sqrt(sup[2](a) - sup[1](a) ** 2) for a in u])])
        X[:, vista @ normal < 0.02] = np.nan
        ax.plot(*X, color=ROJO, lw=1.8, zorder=5)
        ax.view_init(elev, azim)
        ax.set(xlim=(-0.95, 0.95), ylim=(-0.95, 0.95), zlim=(-0.95, 0.95))
        ax.set_box_aspect((1, 1, 1), zoom=1.45)
        ax.set_axis_off()
        fig.text((k + 0.5) / 3, 0.93, nombre, ha="center")
    fig.subplots_adjust(0, 0, 1, 0.92, 0, 0)
    fig.savefig(Path(__file__).with_suffix(".pdf"))


if __name__ == "__main__":
    main()

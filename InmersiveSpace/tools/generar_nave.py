#!/usr/bin/env python3
"""Genera assets/models/ship.obj y ship.mtl. El frente de la nave es -Z."""
import math
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "assets" / "models"
COLORS = {
    "hull": (0.72, 0.75, 0.80), "dark": (0.25, 0.27, 0.32), "wing": (0.33, 0.42, 0.60),
    "accent": (0.85, 0.30, 0.12), "glass": (0.12, 0.45, 0.65),
}
faces = {name: [] for name in COLORS}


def add_part(material, polygons):
    """Agrega una pieza convexa orientando sus caras hacia afuera."""
    points = [p for poly in polygons for p in poly]
    center = [sum(p[i] for p in points) / len(points) for i in range(3)]
    for poly in polygons:
        for k in range(1, len(poly) - 1):
            a, b, c = poly[0], poly[k], poly[k + 1]
            u = [b[i] - a[i] for i in range(3)]
            v = [c[i] - a[i] for i in range(3)]
            n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
            length = math.sqrt(sum(x * x for x in n))
            if length < 1e-9:
                continue
            n = [x / length for x in n]
            middle = [(a[i] + b[i] + c[i]) / 3 - center[i] for i in range(3)]
            if sum(n[i] * middle[i] for i in range(3)) < 0:
                b, c, n = c, b, [-x for x in n]
            faces[material].append(((a, b, c), n))


def loft(material, sections, sides=10, x=0.0):
    """Une secciones elípticas (z, semiancho, semialto, y)."""
    rings = [[(x + w * math.cos(2 * math.pi * (i + 0.5) / sides), y + h * math.sin(2 * math.pi * (i + 0.5) / sides), z)
              for i in range(sides)] for z, w, h, y in sections]
    for first, second in zip(rings, rings[1:]):
        # Cada tramo es convexo por separado.
        add_part(material, [[first[i], first[(i + 1) % sides], second[(i + 1) % sides], second[i]] for i in range(sides)])
    for ring, inner in ((rings[0], rings[1]), (rings[-1], rings[-2])):
        z = ring[0][2] + (ring[0][2] - inner[0][2]) * 0.001
        cap = [(p[0], p[1], z) for p in ring]
        add_part(material, [cap, inner])
        faces[material][-(sides - 2):] = []  # la tapa interior solo servía para orientar


def slab(material, root, tip):
    """Prisma entre dos perfiles (x, y, z_delante, z_detrás, dx, dy de medio grosor)."""
    def profile(p):
        x, y, z0, z1, dx, dy = p
        return [(x - dx, y - dy, z0), (x + dx, y + dy, z0), (x + dx, y + dy, z1), (x - dx, y - dy, z1)]
    a, b = profile(root), profile(tip)
    add_part(material, [a, b] + [[a[i], a[(i + 1) % 4], b[(i + 1) % 4], b[i]] for i in range(4)])


loft("hull", [(-2.8, .05, .04, -.06), (-2.0, .26, .18, -.03), (-.8, .48, .34, 0), (.6, .56, .40, 0), (1.6, .40, .30, 0)])
loft("glass", [(-1.35, .05, .03, .24), (-.8, .21, .19, .30), (-.2, .25, .24, .34), (.6, .10, .08, .38)])
for side in (-1, 1):
    loft("dark", [(.2, .19, .19, 0), (.7, .27, .27, 0), (1.75, .22, .22, 0)], x=side * .74)
    slab("wing", (side * .45, 0, -.7, 1.4, 0, .07), (side * 1.9, -.16, .38, 1.47, 0, .045))
    slab("accent", (side * 1.9, -.16, .38, 1.47, 0, .045), (side * 2.65, -.25, .95, 1.5, 0, .03))
    loft("dark", [(-.6, .035, .035, -.25), (.3, .07, .07, -.25), (1.6, .06, .06, -.25)], sides=6, x=side * 2.68)
    slab("wing", (side * .42, .25, .5, 1.6, .035, 0), (side * .85, 1.05, 1.25, 1.85, .02, 0))

OUT.mkdir(parents=True, exist_ok=True)
with open(OUT / "ship.mtl", "w") as mtl:
    for name, color in COLORS.items():
        mtl.write(f"newmtl {name}\nKd {color[0]} {color[1]} {color[2]}\nd 1.0\n\n")
with open(OUT / "ship.obj", "w") as obj:
    obj.write("mtllib ship.mtl\no ship\nvt 0 0\n")
    v = n = 0
    for name, triangles in faces.items():
        obj.write(f"usemtl {name}\n")
        for points, normal in triangles:
            for p in points:
                obj.write("v {:.4f} {:.4f} {:.4f}\n".format(*p))
            obj.write("vn {:.4f} {:.4f} {:.4f}\n".format(*normal))
            v, n = v + 3, n + 1
            obj.write(f"f {v-2}/1/{n} {v-1}/1/{n} {v}/1/{n}\n")
print(f"{n} triangulos")

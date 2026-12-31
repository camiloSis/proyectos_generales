"""Las cuentas de shaders/kerr.glsl y shaders/disco.glsl repetidas en NumPy, con números de 32 bits
como la tarjeta gráfica. Si se cambian esos archivos hay que cambiar este.

Los arreglos llevan un rayo por fila. Con F = np.float64 sirve de referencia más precisa.
"""
import numpy as np

F = np.float32
CAPTURADO, ESCAPA, SIN_PASOS, ANILLO = 0, 1, 2, 3
CRUCES = 4


def punto(a, b):
    return np.sum(a * b, axis=1, dtype=F)


def radio(a, x):
    a2 = F(a * a)
    rho2 = punto(x, x) - a2
    raiz = np.sqrt(rho2 * rho2 + F(4) * a2 * x[:, 2] ** 2)
    otra = F(2) * a2 * x[:, 2] ** 2 / np.maximum(raiz - rho2, F(1e-12))
    return np.sqrt(np.where(rho2 > 0, F(0.5) * (rho2 + raiz), otra))


def lado_en(a, desde, lado, x):
    corta = desde[:, 2] * x[:, 2] < 0
    t = np.where(corta, desde[:, 2] / np.where(corta, desde[:, 2] - x[:, 2], F(1)), F(0))[:, None]
    corte = desde[:, :2] + t * (x[:, :2] - desde[:, :2])
    return np.where(corta & (punto(corte, corte) < F(a * a)), -lado, lado)


def campo(a, q, x, lado):
    a, a2 = F(a), F(a * a)
    r = np.maximum(radio(a, x), F(1e-4))
    r2 = r * r
    junto = np.where(x[:, 2] < 0, F(-1), F(1)) * np.sqrt(np.maximum(F(1) - punto(x[:, :2], x[:, :2]) / (r2 + a2), F(0)))
    coseno = np.where(r > F(0.1), x[:, 2] / r, junto)
    r = lado * r
    k = np.stack([(r * x[:, 0] + a * x[:, 1]) / (r2 + a2), (r * x[:, 1] - a * x[:, 0]) / (r2 + a2), lado * coseno], axis=1)
    sigma = np.maximum(r2 + a2 * coseno * coseno, F(1e-8))
    return r, (F(2) * r - F(q * q)) / sigma, k, sigma


def horizonte(a, q):
    d = 1 - a * a - q * q
    return F(0) if d < 0 else F(1 + np.sqrt(d))


def radio_sin_retorno(a, q):
    dentro, fuera = float(horizonte(a, q)), 3.0
    for _ in range(16):
        r = 0.5 * (dentro + fuera)
        if r * r - 3 * r + 2 * q * q + 2 * a * np.sqrt(max(r - q * q, 0)) < 0:
            dentro = r
        else:
            fuera = r
    return F(dentro)


def hamiltoniano(a, q, x, p, pt, lado):
    _, f, k, _ = campo(a, q, x, lado)
    s = punto(k, p) - pt
    return F(0.5) * (punto(p, p) - pt * pt - f * s * s)


def distancia_al_anillo(a, x):
    return np.hypot(np.sqrt(punto(x[:, :2], x[:, :2])) - F(a), x[:, 2])


def derivar(a, q, desde, lado, x, p, pt):
    r, f, k, sigma = campo(a, q, x, lado_en(a, desde, lado, x))
    a, a2 = F(a), F(a * a)
    coseno, d = k[:, 2], r * r + a2
    s = punto(k, p) - pt
    dx = p - (f * s)[:, None] * k
    grad_r = r[:, None] * x
    grad_r[:, 2] += a2 * coseno
    grad_r /= sigma[:, None]
    grad_coseno = np.stack([-coseno * x[:, 0], -coseno * x[:, 1], r * (F(1) - coseno * coseno)], axis=1) / sigma[:, None]
    grad_f = F(2) * (grad_r - f[:, None] * (r[:, None] * grad_r + (a2 * coseno)[:, None] * grad_coseno)) / sigma[:, None]
    grad_s = ((punto(x[:, :2], p[:, :2]) - F(2) * r * punto(k[:, :2], p[:, :2])) / d)[:, None] * grad_r + p[:, 2:] * grad_coseno
    grad_s[:, 0] += (r * p[:, 0] - a * p[:, 1]) / d
    grad_s[:, 1] += (r * p[:, 1] + a * p[:, 0]) / d
    return dx, s[:, None] * (F(0.5) * s[:, None] * grad_f + f[:, None] * grad_s)


def rayo_de_camara(a, q, x, d):
    _, f, k, _ = campo(a, q, x, np.ones(len(x), dtype=F))
    w = np.sqrt(F(1) + f)
    n = d - ((F(1) - F(1) / w) * punto(k, d))[:, None] * k
    v = n + (f / w)[:, None] * k
    kv = -w + punto(k, v)
    return v + (f * kv)[:, None] * k, w + f * kv


def cruce_del_plano(x0, v0, x1, v1):
    c2 = F(3) * (x1 - x0) - F(2) * v0 - v1
    c3 = F(2) * (x0 - x1) + v0 + v1
    t = x0[:, 2] / (x0[:, 2] - x1[:, 2])
    for _ in range(3):
        z = x0[:, 2] + t * (v0[:, 2] + t * (c2[:, 2] + t * c3[:, 2]))
        dz = v0[:, 2] + t * (F(2) * c2[:, 2] + F(3) * t * c3[:, 2])
        t = np.where(np.abs(dz) > F(1e-9), np.clip(t - z / np.where(dz == 0, F(1), dz), F(0), F(1)), t)
    t = t[:, None]
    punto_ = x0 + t * (v0 + t * (c2 + t * c3))
    punto_[:, 2] = 0
    return punto_


class Resultado:
    """Un valor por rayo: estado, pasos, x, p, lado, direccion, cruces y cruce."""


def trazar(a, q, x, p, pt, h0, corte=True):
    """corte = False: solo captura junto al horizonte, para comprobar el corte del radio sin retorno."""
    mas = horizonte(a, q)
    sin_retorno = radio_sin_retorno(a, q) if mas > 0 and corte else F(0)
    pasos_maximos = int(700 * max(1.0, 0.2 / h0) * (1 if mas > 0 else 3))  # igual que en prototipo.glsl
    n = len(x)
    res = Resultado()
    res.x, res.p, res.lado = x.copy(), p.copy(), np.ones(n, dtype=F)
    res.estado, res.pasos = np.full(n, SIN_PASOS), np.full(n, pasos_maximos)
    res.direccion = np.zeros_like(x)
    res.cruces, res.cruce = np.zeros(n, dtype=int), np.zeros((n, CRUCES, 3), dtype=F)
    limite = np.maximum(F(40), F(2) * np.sqrt(punto(x, x)))
    vivos = np.arange(n)

    def acabar(cuales, estado, i):
        res.estado[vivos[cuales]], res.pasos[vivos[cuales]] = estado, i

    for i in range(pasos_maximos):
        r = radio(a, res.x[vivos])
        if mas > 0:
            fin = r < F(1.01) * mas
            acabar(fin, CAPTURADO, i)
            libre = np.maximum(r - F(0.9) * mas, F(0.05))
        else:
            libre = distancia_al_anillo(a, res.x[vivos])
            fin = libre < F(0.001)
            acabar(fin, ANILLO, i)
            rs, a2 = res.lado[vivos] * r, F(a * a)
            libre = libre * np.minimum((rs * rs - F(2) * rs + a2 + F(q * q)) / (rs * rs + a2), F(1))
        vivos, r, libre = vivos[~fin], r[~fin], libre[~fin]
        if len(vivos) == 0:
            break
        x0, p0, t, lado = res.x[vivos], res.p[vivos], pt[vivos], res.lado[vivos]
        dx, dp = derivar(a, q, x0, lado, x0, p0, t)

        coseno = x0[:, 2] / np.maximum(r, F(1e-4))
        crece = r * punto(x0, dx) + F(a * a) * coseno * dx[:, 2]
        cae = (r < sin_retorno) & (crece < 0)
        acabar(cae, CAPTURADO, i)
        sale = (r > limite[vivos]) & (punto(x0, dx) > 0)
        acabar(sale, ESCAPA, i)
        res.direccion[vivos[sale]] = dx[sale] / np.linalg.norm(dx[sale], axis=1, keepdims=True)
        sigue = ~(sale | cae)
        vivos, libre, dx, dp, x0, p0, t, lado = (v[sigue] for v in (vivos, libre, dx, dp, x0, p0, t, lado))
        if len(vivos) == 0:
            break
        h = (F(h0) * libre / np.sqrt(punto(dx, dx)))[:, None]
        medio = F(0.5) * h
        dx2, dp2 = derivar(a, q, x0, lado, x0 + medio * dx, p0 + medio * dp, t)
        dx3, dp3 = derivar(a, q, x0, lado, x0 + medio * dx2, p0 + medio * dp2, t)
        dx4, dp4 = derivar(a, q, x0, lado, x0 + h * dx3, p0 + h * dp3, t)
        nuevo = x0 + h / F(6) * (dx + F(2) * dx2 + F(2) * dx3 + dx4)
        lado = lado_en(a, x0, lado, nuevo)
        corta = (x0[:, 2] * nuevo[:, 2] < 0) & (lado > 0) & (res.cruces[vivos] < CRUCES)
        c = vivos[corta]
        if len(c):
            res.cruce[c, res.cruces[c]] = cruce_del_plano(x0[corta], (h * dx)[corta], nuevo[corta], (h * dx4)[corta])
            res.cruces[c] += 1
        res.lado[vivos] = lado
        res.x[vivos] = nuevo
        res.p[vivos] = p0 + h / F(6) * (dp + F(2) * dp2 + F(2) * dp3 + dp4)
    return res


def camara(a, q, distancia, angulos, fuera_del_plano=0.0):
    """Cámara en (0, -distancia, 0) mirando al centro. angulos: hacia +x, en radianes."""
    n = len(angulos)
    x = np.tile(np.array([0, -distancia, 0], dtype=F), (n, 1))
    d = np.stack([np.sin(angulos), np.cos(angulos), np.full(n, fuera_del_plano)], axis=1).astype(F)
    d /= np.linalg.norm(d, axis=1, keepdims=True)
    p, pt = rayo_de_camara(a, q, x, d)
    return x, p, pt


def camara_elevada(a, q, distancia, altura, apertura, lado):
    """Imagen de lado x lado rayos desde una cámara a `altura` radianes sobre el plano ecuatorial."""
    c = distancia * np.array([0, -np.cos(altura), np.sin(altura)])
    frente, derecha = -c / distancia, np.array([1.0, 0, 0])
    arriba = np.cross(derecha, frente)
    u, v = np.meshgrid(np.linspace(-apertura, apertura, lado), np.linspace(-apertura, apertura, lado))
    d = frente + u.reshape(-1, 1) * derecha + v.reshape(-1, 1) * arriba
    d /= np.linalg.norm(d, axis=1, keepdims=True)
    x = np.tile(c, (len(d), 1)).astype(F)
    p, pt = rayo_de_camara(a, q, x, d.astype(F))
    return x, p, pt


def momento_angular(x, p):
    return x[:, 0] * p[:, 1] - x[:, 1] * p[:, 0]


def radio_isco(a):
    z1 = 1 + (1 - a * a) ** (1 / 3) * ((1 + a) ** (1 / 3) + (1 - a) ** (1 / 3))
    z2 = np.sqrt(3 * a * a + z1 * z1)
    return 3 + z2 - np.sqrt((3 - z1) * (3 + z1 + 2 * z2))


def corrimiento(a, x_salida, p_salida, pt, x):
    r, f, k, _ = campo(a, 0.0, x, np.ones(len(x), dtype=F))
    omega = F(1) / (r ** F(1.5) + F(a))
    v = omega[:, None] * np.stack([-x[:, 1], x[:, 0], np.zeros_like(r)], axis=1)
    kv = F(1) + punto(k, v)
    norma = F(1) - punto(v, v) - f * kv * kv
    return np.sqrt(np.maximum(norma, F(0))) / (pt + omega * momento_angular(x_salida, p_salida))

#include "Validacion.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <vector>

#include "Fisica.h"

namespace {

int fallas = 0;

void comprobar(const char* nombre, double medido, double esperado, double tolerancia, const char* unidad) {
    const bool bien = std::fabs(medido - esperado) <= tolerancia;
    if (!bien) ++fallas;
    std::printf("  %s %-38s medido %10.4f  esperado %10.4f  %s\n", bien ? "OK   " : "FALLA", nombre, medido, esperado, unidad);
}

// Radio angular de la sombra para el observador quieto (Synge).
double sombraQuieto(double r) {
    return std::asin(std::min(1.0, fisica::kParametroCritico / r * std::sqrt(1.0 - 1.0 / r)));
}

// Mira al ángulo dado desde el centro del agujero con un campo muy estrecho y
// busca el píxel donde el cielo aparece.
double medirSombra(const Trazador& trazador, double r, bool estatico, double esperado, const Calidad& calidad = kCalidades[2],
                   double quietud = 0.0) {
    constexpr int kAncho = 2048;
    constexpr float kCampo = 3.0f;
    const float a = static_cast<float>(esperado);
    Vista vista;
    vista.posicion = {0.0f, 0.0f, static_cast<float>(r)};
    vista.frente = {std::sin(a), 0.0f, -std::cos(a)};
    vista.derecha = {std::cos(a), 0.0f, std::sin(a)};
    vista.estatico = estatico;
    vista.quietud = static_cast<float>(quietud);
    vista.disco = false;
    // El campo es vertical: se compensa la forma alargada del destino.
    vista.campoVertical = 2.0f * std::atan(std::tan(kCampo * 0.5f * DEG2RAD) / static_cast<float>(kAncho)) * RAD2DEG;
    const RenderTexture2D destino = cargarDestino(kAncho, 1, PIXELFORMAT_UNCOMPRESSED_R32G32B32A32);
    trazador.dibujar(vista, calidad, destino, Trazador::Salida::Direccion);
    Image imagen = LoadImageFromTexture(destino.texture);
    const float* datos = static_cast<const float*>(imagen.data);
    int borde = 0;
    while (borde < kAncho && datos[borde * 4 + 3] < 0.5f) ++borde;
    UnloadImage(imagen);
    UnloadRenderTexture(destino);
    const double x = 2.0 * borde / kAncho - 1.0;
    return esperado + std::atan(x * std::tan(kCampo * 0.5 * DEG2RAD));
}

void validarCaida() {
    std::printf("Caida desde r = 20: dr/dtau = -raiz(r_s/r), integrada numericamente\n");
    double r = 20.0, tau = 0.0;
    while (r > 1.0) {
        const double paso = 1e-4 * r, medio = r - paso / 2;
        tau += paso * std::sqrt(medio);
        r -= paso;
    }
    comprobar("tiempo propio hasta el horizonte", tau + (r - 1.0),
              fisica::tiempoHastaSingularidad(20.0) - fisica::tiempoHastaSingularidad(1.0), 1e-3, "r_s/c");
    comprobar("del horizonte a la singularidad", fisica::tiempoHastaSingularidad(1.0) * fisica::kSegundosPorUnidad, 28.24,
              0.01, "s");
}

void validarSombra(const Trazador& trazador) {
    std::printf("Sombra, observador quieto: sen(a) = (3*raiz(3)/2)*(r_s/r)*raiz(1 - r_s/r)\n");
    for (const double r : {1.5, 2.0, 3.0, 6.0, 10.0, 20.0, 50.0}) {
        const double a = sombraQuieto(r);
        comprobar(TextFormat("r = %.2f", r), medirSombra(trazador, r, true, a) * RAD2DEG, a * RAD2DEG, 0.01, "grados");
    }
    std::printf("Sombra, observador en caida (fuera y dentro del horizonte)\n");
    for (const double r : {20.0, 6.0, 3.0, 1.6, 1.2, 1.0, 0.6, 0.3, 0.1, 0.05}) {
        const double a = fisica::sombraEnCaida(r);
        comprobar(TextFormat("r = %.2f", r), medirSombra(trazador, r, false, a) * RAD2DEG, a * RAD2DEG, 0.01, "grados");
    }
}

// --- Segundo cálculo, independiente del shader ------------------------------
// Ecuaciones de Hamilton en coordenadas cartesianas de Painlevé-Gullstrand, con doble
// precisión: H = (-(p_t + V·p)^2 + p·p)/2, donde V = -x/r^(3/2) es la caída del espacio.

struct Vec {
    double x, y, z;
};
Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec operator*(Vec a, double k) { return {a.x * k, a.y * k, a.z * k}; }
double punto(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
double largo(Vec a) { return std::sqrt(punto(a, a)); }

struct Foton {
    Vec x, p;
};

Foton derivada(const Foton& f, double pt) {
    const double r = largo(f.x), k = 1.0 / (r * std::sqrt(r)), xp = punto(f.x, f.p);
    const Vec v = f.x * -k;
    const double w = pt - k * xp;  // p_t + V·p
    return {f.p + v * -w, (f.p * -k + f.x * (1.5 * xp * k / (r * r))) * w};
}

Foton avanzar(const Foton& f, double pt, double h) {
    const auto suma = [](const Foton& a, const Foton& b, double k) { return Foton{a.x + b.x * k, a.p + b.p * k}; };
    const Foton a = derivada(f, pt), b = derivada(suma(f, a, h / 2), pt), c = derivada(suma(f, b, h / 2), pt),
                d = derivada(suma(f, c, h), pt);
    return suma(suma(suma(suma(f, a, h / 6), b, h / 3), c, h / 3), d, h / 6);
}

struct Resultado {
    bool escapa = false;
    Vec direccion{};
    double cruces[4]{};  // r1, g1, r2, g2
};

Resultado trazarExacto(Vec camara, Vec n, bool estatico) {
    const double r0 = largo(camara), beta = fisica::velocidad(r0);
    const Vec afuera = camara * (1.0 / r0);
    Foton f{camara, n * -1.0};  // el fotón viaja en contra de la mirada
    double frecuencia = 1.0;
    if (estatico) {
        // Del marco quieto al marco que cae, con velocidad -beta radial.
        const double gamma = 1.0 / std::sqrt(1.0 - beta * beta), radial = punto(f.p, afuera);
        frecuencia = gamma * (1.0 + beta * radial);
        f.p = f.p + afuera * (gamma * (radial + beta) - radial);
    }
    const double pt = -frecuencia + beta * punto(f.p, afuera);
    Resultado res;
    int cruces = 0;
    for (int i = 0; i < 200000; ++i) {
        const double r = largo(f.x);
        if (r > 20000.0) {
            res.escapa = true;
            res.direccion = f.x * (1.0 / r);
            break;
        }
        // Hacia atrás el rayo capturado se pega al horizonte y su momento crece sin límite.
        if (largo(f.p) > 1e5) break;
        const double h = -0.01 * r / std::max({largo(derivada(f, pt).x), largo(f.p), 1.0});
        const Foton g = avanzar(f, pt, h);
        if (f.x.y * g.x.y < 0.0) {
            double a = 0.0, b = 1.0;
            Foton m = f;
            for (int k = 0; k < 50; ++k) {
                const double t = (a + b) / 2;
                m = avanzar(f, pt, h * t);
                (m.x.y * f.x.y > 0.0 ? a : b) = t;
            }
            const double rd = largo(m.x);
            if (rd > fisica::kDiscoInterior && rd < fisica::kDiscoExterior && cruces < 2) {
                const double omega = std::sqrt(0.5 / (rd * rd * rd)), ut = 1.0 / std::sqrt(1.0 - 1.5 / rd);
                const double giro = m.x.z * m.p.x - m.x.x * m.p.z;  // momento angular respecto a y
                res.cruces[cruces * 2] = rd;
                res.cruces[cruces * 2 + 1] = 1.0 / (ut * (-pt - omega * giro));
                ++cruces;
            }
        }
        f = g;
    }
    return res;
}

Image leer(const Trazador& trazador, const Vista& vista, int ancho, int alto, Trazador::Salida salida) {
    const RenderTexture2D destino = cargarDestino(ancho, alto, PIXELFORMAT_UNCOMPRESSED_R32G32B32A32);
    trazador.dibujar(vista, kCalidades[2], destino, salida);
    const Image imagen = LoadImageFromTexture(destino.texture);
    UnloadRenderTexture(destino);
    return imagen;
}

// Cambio típico (mediana) en la dirección de los rayos entre dos posiciones.
double diferencia(const Trazador& trazador, double r1, double r2) {
    Vista vista;
    vista.frente = Vector3{0.8f, 0.0f, -0.6f};
    vista.derecha = Vector3{0.6f, 0.0f, 0.8f};
    vista.campoVertical = 100.0f;
    Image imagenes[2];
    for (int i = 0; i < 2; ++i) {
        vista.posicion = {0.0f, 0.0f, static_cast<float>(i == 0 ? r1 : r2)};
        imagenes[i] = leer(trazador, vista, 160, 90, Trazador::Salida::Direccion);
    }
    const float* a = static_cast<const float*>(imagenes[0].data);
    const float* b = static_cast<const float*>(imagenes[1].data);
    std::vector<double> cambios;
    for (int i = 0; i < 160 * 90; ++i) {
        if (a[i * 4 + 3] < 0.5f || b[i * 4 + 3] < 0.5f) continue;
        const double d = std::sqrt(std::pow(a[i * 4] - b[i * 4], 2) + std::pow(a[i * 4 + 1] - b[i * 4 + 1], 2) +
                                   std::pow(a[i * 4 + 2] - b[i * 4 + 2], 2));
        cambios.push_back(std::isfinite(d) ? d : 1e9);
    }
    for (Image& imagen : imagenes) UnloadImage(imagen);
    if (cambios.size() < 1000) return 1e9;
    std::nth_element(cambios.begin(), cambios.begin() + static_cast<std::ptrdiff_t>(cambios.size() / 2), cambios.end());
    return cambios[cambios.size() / 2] * RAD2DEG;
}

void validarContinuidad(const Trazador& trazador) {
    std::printf("Continuidad: giro tipico de los rayos al moverse 0.04 r_s\n");
    const double fuera = diferencia(trazador, 1.06, 1.02), cruce = diferencia(trazador, 1.02, 0.98),
                 dentro = diferencia(trazador, 0.98, 0.94);
    comprobar("al cruzar, frente a la media de fuera y dentro", cruce, (fuera + dentro) / 2, 0.03 * fuera, "grados");
}

void validarRayos(const Trazador& trazador, double r, bool estatico, double inclinacion) {
    constexpr int kAncho = 48, kAlto = 27;
    const double elevacion = 0.21;
    const Vec camara{0.0, r * std::sin(elevacion), r * std::cos(elevacion)};
    const Vec afuera = camara * (1.0 / r), arriba0{0.0, std::cos(elevacion), -std::sin(elevacion)};
    const Vec frente = afuera * -std::cos(inclinacion) + arriba0 * std::sin(inclinacion);
    const Vec arriba = arriba0 * std::cos(inclinacion) + afuera * std::sin(inclinacion);
    const auto aFloat = [](Vec v) {
        return Vector3{static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
    };
    Vista vista;
    vista.posicion = aFloat(camara);
    vista.frente = aFloat(frente);
    vista.arriba = aFloat(arriba);
    vista.estatico = estatico;
    vista.disco = false;  // sin gas que corte el rayo antes de tiempo
    vista.campoVertical = 80.0f;
    Image dir = leer(trazador, vista, kAncho, kAlto, Trazador::Salida::Direccion);
    Image cru = leer(trazador, vista, kAncho, kAlto, Trazador::Salida::Cruces);
    const float* d = static_cast<const float*>(dir.data);
    const float* q = static_cast<const float*>(cru.data);

    double peorAngulo = 0.0, peorRadio = 0.0, peorG = 0.0;
    int rayos = 0, distintos = 0, conDisco = 0;
    const double tangente = std::tan(40.0 * DEG2RAD);
    for (int i = 0; i < kAncho * kAlto; i += 2) {
        const double nx = (2.0 * (i % kAncho) + 1.0) / kAncho - 1.0, ny = (2.0 * (i / kAncho) + 1.0) / kAlto - 1.0;
        Vec n = frente + Vec{1.0, 0.0, 0.0} * (nx * tangente * kAncho / kAlto) + arriba * (ny * tangente);
        n = n * (1.0 / largo(n));
        // Junto al rayo crítico cualquier diferencia mínima crece sin límite: se omite.
        const double c = punto(n, afuera), s = std::sqrt(1.0 - c * c), beta = fisica::velocidad(r);
        const double b = estatico ? r * s / std::sqrt(1.0 - 1.0 / r) : r * s / std::max(1.0 + beta * c, 1e-9);
        if (std::fabs(b / fisica::kParametroCritico - 1.0) < 0.01) continue;
        const Resultado exacto = trazarExacto(camara, n, estatico);
        ++rayos;
        if (exacto.escapa != (d[i * 4 + 3] > 0.5f)) {
            ++distintos;
            continue;
        }
        if (exacto.escapa) {
            const Vec dif = Vec{d[i * 4], d[i * 4 + 1], d[i * 4 + 2]} + exacto.direccion * -1.0;
            peorAngulo = std::max(peorAngulo, largo(dif) * RAD2DEG);
        }
        for (int k = 0; k < 2; ++k) {
            const double rd = exacto.cruces[k * 2], medido = q[i * 4 + k * 2];
            const bool orilla = std::fabs(rd - 3.0) < 0.01 || std::fabs(rd - 12.0) < 0.05;
            if ((rd > 0.0) != (medido > 0.0) && !orilla && rd > 0.0) ++distintos;
            if (rd <= 0.0 || medido <= 0.0) continue;
            ++conDisco;
            peorRadio = std::max(peorRadio, std::fabs(medido - rd) / rd);
            peorG = std::max(peorG, std::fabs(q[i * 4 + k * 2 + 1] - exacto.cruces[k * 2 + 1]) / exacto.cruces[k * 2 + 1]);
        }
    }
    UnloadImage(dir);
    UnloadImage(cru);
    const bool bien = distintos == 0 && peorAngulo < 0.1 && peorRadio < 0.002 && peorG < 0.002 && rayos > 100;
    if (!bien) ++fallas;
    std::printf("  %s %s r = %-5.2f %4d rayos, %4d cruces | cielo %.4f grados, radio %.4f %%, g %.4f %%, distintos %d\n",
                bien ? "OK   " : "FALLA", estatico ? "quieto" : "caida ", r, rayos, conDisco, peorAngulo, peorRadio * 100.0,
                peorG * 100.0, distintos);
}

}  // namespace

int validar(const Trazador& trazador) {
    validarCaida();
    validarSombra(trazador);
    std::printf("Sombra con la calidad 1\n");
    for (const double r : {20.0, 3.0, 1.0, 0.1}) {
        const double a = fisica::sombraEnCaida(r);
        comprobar(TextFormat("r = %.2f", r), medirSombra(trazador, r, false, a, kCalidades[0]) * RAD2DEG, a * RAD2DEG, 0.05, "grados");
    }
    std::printf("Sombra del modo cinematografico\n");
    double antes = 0.0;
    for (const double r : {20.0, 5.0, 3.0, 2.0, 1.3, 1.01, 0.99, 0.5}) {
        // Lejos debe coincidir con la formula del observador quieto.
        const double a = r >= 5.0 ? sombraQuieto(r) : fisica::sombraCine(r);
        const double medido = medirSombra(trazador, r, false, a, kCalidades[2], fisica::quietud(r));
        comprobar(TextFormat("r = %.2f", r), medido * RAD2DEG, a * RAD2DEG, 0.01, "grados");
        if (medido < antes) comprobar("la sombra no debe encoger", medido, antes, 0.0, "rad");
        antes = medido;
    }
    validarContinuidad(trazador);
    std::printf("Rayos frente a un calculo independiente (mayor diferencia)\n");
    for (const double r : {20.0, 6.0, 2.0, 1.2}) validarRayos(trazador, r, true, 0.0);
    for (const double r : {20.0, 6.0, 2.0, 1.0}) validarRayos(trazador, r, false, 0.0);
    for (const double r : {0.8, 0.4, 0.1}) validarRayos(trazador, r, false, 1.4);
    std::printf("fallas: %d\n", fallas);
    return fallas;
}

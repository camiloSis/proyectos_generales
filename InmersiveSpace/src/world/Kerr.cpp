#include "world/Kerr.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace {

using Four = std::array<double, 4>;  // x, y, z, t

double outer(double spin) { return 0.5 * (1.0 + std::sqrt(1.0 - spin * spin)); }

// Distancia al centro de la superficie r constante, que es un elipsoide.
float along(double spin, double r, float up) {
    const double a = 0.5 * spin, u2 = std::min(1.0, static_cast<double>(up) * static_cast<double>(up));
    if (r <= 0.0) return 0.0f;
    return static_cast<float>(1.0 / std::sqrt((1.0 - u2) / (r * r + a * a) + u2 / (r * r)));
}

Four combine(const Four& p, double s, const Four& q, double t) {
    Four sum{};
    for (std::size_t i = 0; i < 4; ++i) sum[i] = p[i] * s + q[i] * t;
    return sum;
}

Vector4 narrow(const Four& p) {
    return {static_cast<float>(p[0]), static_cast<float>(p[1]), static_cast<float>(p[2]), static_cast<float>(p[3])};
}

}  // namespace

float kerr::horizon(float spin) { return static_cast<float>(outer(static_cast<double>(spin))); }

float kerr::innerStableOrbit(float spin) {
    // Bardeen, Press y Teukolsky (1972).
    const double s = static_cast<double>(spin);
    const double z1 = 1.0 + std::cbrt(1.0 - s * s) * (std::cbrt(1.0 + s) + std::cbrt(1.0 - s));
    const double z2 = std::sqrt(3.0 * s * s + z1 * z1);
    return static_cast<float>(0.5 * (3.0 + z2 - std::sqrt((3.0 - z1) * (3.0 + z1 + 2.0 * z2))));
}

float kerr::horizonAlong(float spin, float up) {
    return along(static_cast<double>(spin), outer(static_cast<double>(spin)), up);
}

float kerr::innerHorizon(float spin) { return 1.0f - horizon(spin); }

float kerr::orbitRate(float spin, float r) {
    constexpr float kRoot = 0.70710678f;  // raíz de M
    const float still = std::max(1.0f - 2.0f * spin, 0.0f);
    const float rate = kRoot / (std::pow(r, 1.5f) + 0.5f * spin * kRoot);
    return still > 0.0f ? rate * (1.0f + still / (r - 1.0f)) : rate;
}

kerr::Observer kerr::observerAt(float spin, Vector3 position, float stillness) {
    const double a = 0.5 * static_cast<double>(spin), a2 = a * a;
    const double x = static_cast<double>(position.x), y = static_cast<double>(position.y), z = static_cast<double>(position.z);
    const double flat = x * x + y * y + z * z - a2;
    const double r2 = 0.5 * (flat + std::sqrt(flat * flat + 4.0 * a2 * z * z)), r = std::sqrt(r2);
    const double w = r2 + a2, cosine = z / r, sigma = r2 + a2 * cosine * cosine;
    const double rho = std::hypot(x, y), sine = rho / std::sqrt(w);
    // Direcciones de los ejes esferoidales en el espacio plano de fondo.
    const double cx = rho > 1e-9 ? x / rho : 1.0, cy = rho > 1e-9 ? y / rho : 0.0;
    const double lift = std::sqrt(sigma);
    const Four radial{cx * r * sine / lift, cy * r * sine / lift, std::sqrt(w) * cosine / lift, 0.0};
    const Four polar{cx * std::sqrt(w) * cosine / lift, cy * std::sqrt(w) * cosine / lift, -r * sine / lift, 0.0};
    const Four around{-cy, cx, 0.0, 0.0};

    // Métrica: plana + f l l.
    const double f = r * r2 / (r2 * r2 + a2 * z * z);
    const Four l{(r * x + a * y) / w, (r * y - a * x) / w, z / r, 1.0};
    const auto dot = [&](const Four& p, const Four& q) {  // de dos covectores
        const auto lift1 = [&](const Four& v) { return l[0] * v[0] + l[1] * v[1] + l[2] * v[2] - v[3]; };
        return p[0] * q[0] + p[1] * q[1] + p[2] * q[2] - p[3] * q[3] - f * lift1(p) * lift1(q);
    };

    // Quien cae desde el reposo en el infinito, sin momento angular.
    const double fallRoot = std::sqrt(r * w);
    const double slope = std::sqrt(w / sigma);  // módulo del gradiente de r
    Four fall = combine(radial, -r / (r + fallRoot) * slope, {0.0, 0.0, 0.0, -1.0}, 1.0);
    // Las otras tres direcciones: la radial es perpendicular a él y a las dos angulares.
    const Four outwardGuess = combine(radial, 1.0, fall, dot(radial, fall));
    Four out = combine(outwardGuess, 1.0 / std::sqrt(dot(outwardGuess, outwardGuess)), fall, 0.0);
    const double drag = l[0] * around[0] + l[1] * around[1];
    const Four turned = combine(around, 1.0, l, f * drag);
    const Four side = combine(turned, 1.0 / std::sqrt(1.0 + f * drag * drag), l, 0.0);

    // Impulso hacia fuera hasta quedar quieto.
    const double delta = r2 - r + a2;
    const double lapse2 = sigma * delta / (w * w - delta * a2 * sine * sine);
    const double speed = static_cast<double>(stillness) * std::sqrt(std::max(1.0 - std::max(lapse2, 0.0), 0.0));
    const double gamma = 1.0 / std::sqrt(std::max(1.0 - speed * speed, 1e-9));
    const Four self = combine(fall, gamma, out, gamma * speed);
    out = combine(out, gamma, fall, gamma * speed);

    Observer observer{};
    observer.time = narrow(combine(self, -1.0, self, 0.0));
    for (std::size_t i = 0; i < 3; ++i) {
        observer.axis[i] = narrow(combine(combine(out, radial[i], polar, polar[i]), 1.0, side, around[i]));
    }
    return observer;
}

float kerr::ergosphere(float spin, float cosine) {
    return 1.0f + std::sqrt(std::max(1.0f - spin * spin * cosine * cosine, 0.0f));
}

namespace {

// (r² + a²)² - a² Δ sin²θ
double spread(double a, double r, double sine2) {
    const double w = r * r + a * a;
    return w * w - a * a * (r * r - 2.0 * r + a * a) * sine2;
}

}  // namespace

float kerr::dragRate(float spin, float r, float cosine) {
    const double a = static_cast<double>(spin), q = static_cast<double>(r), c = static_cast<double>(cosine);
    return static_cast<float>(2.0 * a * q / spread(a, q, 1.0 - c * c));
}

kerr::Drag kerr::dragAt(float spin, float height, float flat) {
    const double a = static_cast<double>(spin), z = static_cast<double>(height), p = static_cast<double>(flat);
    const double sum = p * p + z * z - a * a;
    const double r2 = std::max(0.5 * (sum + std::sqrt(sum * sum + 4.0 * a * a * z * z)), 1e-8);
    Drag drag;
    drag.r = std::sqrt(r2);
    drag.cosine = std::clamp(z / drag.r, -1.0, 1.0);
    const double sine2 = 1.0 - drag.cosine * drag.cosine;
    drag.horizon = 1.0 + std::sqrt(1.0 - a * a);
    drag.ergosphere = 1.0 + std::sqrt(1.0 - a * a * drag.cosine * drag.cosine);
    const double across = spread(a, drag.r, sine2);
    drag.omega = 2.0 * a * drag.r / across;
    const double delta = std::max(r2 - 2.0 * drag.r + a * a, 0.0);
    const double margin = std::sqrt(delta) * (r2 + a * a * drag.cosine * drag.cosine) / (across * std::sqrt(std::max(sine2, 1e-8)));
    drag.least = drag.omega - margin;
    drag.most = drag.omega + margin;
    return drag;
}

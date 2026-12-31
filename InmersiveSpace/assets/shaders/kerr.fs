#version 330

// Agujero negro con rotacion. Cada pixel sigue su rayo hacia atras por una geodesica nula
// de Kerr en coordenadas de Kerr-Schild entrantes, regulares en el horizonte:
//     H = 1/2 (|q|^2 - E^2 - f L^2),  L = l.q - E,  con energia E = 1 en el infinito
// (o -1: junto al horizonte, el disco tambien emite luz que nunca podria salir)
// Longitudes en radios de Schwarzschild (2M), con el eje de giro en z.
uniform samplerCube skyHere;
uniform float time;      // angulo girado por el borde interior del disco

uniform float spin;      // de 0 a 0,99
uniform vec4 lookTime;   // observador: ver kerr::Observer
uniform vec4 lookX;
uniform vec4 lookY;
uniform vec4 lookZ;

uniform vec3 discAxis;   // tambien eje de giro
uniform vec3 discSide;
uniform float discInner;
uniform float discOuter;
uniform vec3 discColor;
uniform float discShown; // 0: sin disco, para ver la sombra entera
uniform int covered;     // 1: el antiverso tapara parte de la imagen, y ahi no hace falta trazar
uniform vec3 cameraAt;   // la camara de verdad, respecto al centro
uniform int beyond;
uniform int backdrop;    // 1: solo fondo, sin profundidad
uniform float shifting;  // 0: sin corrimiento de color ni de brillo

#include "lens.glsl"
#include "star.glsl"

const int MAX_STEPS = 90;
const float ROOT_M = 0.70710678;

float a, a2, energy;

// Velocidad angular del gas; debe coincidir con kerr::orbitRate.
float orbitRate(float r) {
    float still = max(1.0 - 2.0 * spin, 0.0);
    float rate = ROOT_M / (r * sqrt(r) + a * ROOT_M);
    return still > 0.0 ? rate * (1.0 + still / (r - 1.0)) : rate;
}

float orbitPace(float r) { return orbitRate(r) / orbitRate(discInner); }

const float discRate = 1.0;  // ya incluida en time
#include "filmdisc.glsl"

float radiusAt(vec3 x) {
    float flat_ = dot(x, x) - a2;
    return sqrt(0.5 * (flat_ + sqrt(flat_ * flat_ + 4.0 * a2 * x.z * x.z)));
}

// Ecuaciones de Hamilton.
void flow(vec3 x, vec3 q, out vec3 dx, out vec3 dq) {
    float r = radiusAt(x), r2 = r * r;
    float w = 1.0 / (r2 + a2), s = 1.0 / (r2 * r2 + a2 * x.z * x.z);
    float f = r2 * r * s;
    vec3 slope = vec3(x.xy * f, x.z * r * (r2 + a2) * s);  // gradiente de r
    vec3 l = vec3((r * x.xy + a * vec2(x.y, -x.x)) * w, x.z / r);
    float L = dot(l, q) - energy;
    dx = q - f * L * l;
    float level = dot(x.xy, q.xy) * w - 2.0 * r * w * dot(l.xy, q.xy) - x.z * q.z / r2;
    vec3 turn = vec3((r * q.xy + a * vec2(-q.y, q.x)) * w, q.z / r) + level * slope;
    vec3 fade = f * (3.0 / r - 4.0 * r2 * r * s) * slope;
    fade.z -= 2.0 * f * s * a2 * x.z;
    dq = L * (0.5 * L * fade + f * turn);
}

// Color y opacidad del disco donde lo cruza el rayo.
vec4 discGas(vec3 p, vec3 q, float observerRate, float pixel) {
    float r = sqrt(max(dot(p.xy, p.xy) - a2, 0.0));
    if (discShown <= 0.0 || r < discInner || r > discOuter) return vec4(0.0);
    float r2 = r * r, twist = p.x * q.y - p.y * q.x;
    // Orbita circular en el ecuador, a favor del giro.
    float kepler = r * sqrt(r), swing = a * ROOT_M;
    float rate = ROOT_M / (kepler + swing);
    float clock = (kepler + swing) / sqrt(max(kepler * kepler - 1.5 * r2 + 2.0 * swing * kepler, 1e-4));
    float shift = clamp(1.0 / (observerRate * max(clock * (energy + rate * twist), 1e-3)), 0.0, 3.0);
    // Inclinacion con que llega el rayo, para quien acompana al espacio que gira.
    float delta = r2 - r + a2, area = (r2 + a2) * (r2 + a2) - delta * a2;
    float tilt = abs(q.z) * sqrt(r2 * delta / area) / max(energy + a * r / area * twist, 1e-3);
    vec4 gas = filmGas(r, atan(p.y, p.x), pixel / max(tilt, 0.02), mix(1.0, shift, shifting));
    gas.a *= discShown;
    return gas;
}

void main() {
    if (covered == 1 && seesAntiverse(cameraAt, normalize(ray), discAxis, 0.5 * spin, beyond)) {
        finalColor = vec4(0.0, 0.0, 0.0, 1.0);
        gl_FragDepth = 1.0;
        return;
    }
    a = 0.5 * spin;
    a2 = a * a;
    vec3 direction = normalize(ray);
    vec3 side2 = cross(discAxis, discSide);
    mat3 toWorld = mat3(discSide, side2, discAxis);
    vec3 start = -toCenter * toWorld;
    vec3 look = direction * toWorld;
    float D = length(start);

    vec4 momentum = lookTime + look.x * lookX + look.y * lookY + look.z * lookZ;
    energy = momentum.w < 0.0 ? -1.0 : 1.0;
    float rate = max(abs(momentum.w), 1e-4);
    vec3 x = start, q = momentum.xyz / rate;

    vec3 color = vec3(0.0);
    float open = 1.0;  // luz que aun deja pasar lo que esta delante
    float hit = -1.0;  // distancia a lo primero opaco
    bool escaped = false;
    int images = 0;

    vec3 v1, k1;
    flow(x, q, v1, k1);
    for (int i = 0; i < MAX_STEPS; i++) {
        float reach = length(x);
        // Al alejarse el rayo es casi recto y admite tramos mas largos.
        float stride = dot(x, v1) > 0.0 ? clamp(0.1 * reach, 0.3, 0.7) : 0.3;
        float h = min(stride * reach / length(v1), 0.25 * length(q) / max(length(k1), 1e-6));
        vec3 v2, k2, v3, k3, v4, k4;
        flow(x + 0.5 * h * v1, q + 0.5 * h * k1, v2, k2);
        flow(x + 0.5 * h * v2, q + 0.5 * h * k2, v3, k3);
        flow(x + h * v3, q + h * k3, v4, k4);
        vec3 nextX = x + h / 6.0 * (v1 + 2.0 * v2 + 2.0 * v3 + v4);
        vec3 nextQ = q + h / 6.0 * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
        vec3 nextV, nextK;
        flow(nextX, nextQ, nextV, nextK);

        if (x.z * nextX.z < 0.0) {
            // Punto de cruce con el plano, sobre la curva cubica del tramo.
            float t = x.z / (x.z - nextX.z);
            for (int j = 0; j < 2; j++) {
                float t1 = 1.0 - t;
                float z = t1 * t1 * (1.0 + 2.0 * t) * x.z + t * t * (3.0 - 2.0 * t) * nextX.z + h * t * t1 * (t1 * v1.z - t * nextV.z);
                float slope = 6.0 * t * t1 * (nextX.z - x.z) + h * (t1 * (1.0 - 3.0 * t) * v1.z + t * (3.0 * t - 2.0) * nextV.z);
                if (abs(slope) > 1e-6) t = clamp(t - z / slope, 0.0, 1.0);
            }
            float t1 = 1.0 - t;
            vec3 p = t1 * t1 * (1.0 + 2.0 * t) * x + t * t * (3.0 - 2.0 * t) * nextX + h * t * t1 * (t1 * v1 - t * nextV);
            vec3 there = t1 * t1 * (1.0 + 2.0 * t) * q + t * t * (3.0 - 2.0 * t) * nextQ + h * t * t1 * (t1 * k1 - t * nextK);
            float away = length(p - start);
            // Las imagenes repetidas estan cada vez mas comprimidas.
            vec4 gas = discGas(p, there, rate, 0.0016 * (away + 1.0) * pow(6.0, float(images)));
            color += open * gas.a * gas.rgb;
            open *= 1.0 - gas.a;
            if (hit < 0.0 && open < 0.5) hit = away;
            if (open < 0.02) break;
            images++;
        }

        x = nextX;
        q = nextQ;
        v1 = nextV;
        k1 = nextK;
        float r = radiusAt(x);
        float climb = dot(x, v1);
        // Por dentro de la orbita de fotones que le corresponde, lo que baja ya no vuelve:
        // (r^2 + a^2 - a xi)^2 / delta solo crece hacia el horizonte. Si r^2 + a^2 - a xi se
        // anula antes de llegar, el rayo si rebota y hay que seguirlo.
        float r2 = r * r;
        if (r < discInner && r2 * dot(x.xy, v1.xy) + (r2 + a2) * x.z * v1.z < 0.0) {
            float pull = a * (x.x * q.y - x.y * q.x), delta = r2 - r + a2;
            float horizon = 0.5 + sqrt(0.25 - a2);
            if (delta <= 0.0 || (energy * horizon + pull > 0.0 &&
                                 4.0 * energy * r * delta < (energy * (r2 + a2) + pull) * (2.0 * r - 1.0))) break;
        }
        // Lejos y alejandose: estas coordenadas ya no lo desvian.
        if (climb > 0.0 && r > discOuter) {
            float bow = 1.0 - climb / (length(x) * length(v1));
            if (bow < 0.04 || r > 400.0) {
                escaped = true;
                break;
            }
        }
    }

    vec3 final = toWorld * normalize(q);
    vec3 dx = dFdx(final), dy = dFdy(final);
    if (escaped) {
        // Sin disco, una claridad artificial recorta la sombra contra el cielo oscuro.
        color += open * (sampleSky(skyHere, final, dx, dy) + (1.0 - discShown) * vec3(0.13, 0.16, 0.24));
    } else if (hit < 0.0) {
        hit = D + 0.9;  // sombra
    }
    finalColor = vec4(clamp(color, 0.0, 30.0), 1.0);
    gl_FragDepth = hit < 0.0 || backdrop == 1 ? 1.0 : depthOf(direction, hit);
}

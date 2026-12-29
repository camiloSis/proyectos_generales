#version 330

// Agujero de gusano de Ellis: ds^2 = -dt^2 + dl^2 + (l^2 + 1) dO^2, en radios de
// la garganta. l > 0 es este lado y l < 0 el otro. No tiene horizonte ni gravedad:
// la luz se desvia solo por la forma del espacio.
uniform samplerCube skyHere;
uniform samplerCube skyThere;
uniform vec3 frameX;  // orientacion de los cielos; cambia al cruzar
uniform vec3 frameY;
uniform vec3 frameZ;

#include "lens.glsl"

float pull(float l, float b) {
    float r2 = l * l + 1.0;
    return b * b * l / (r2 * r2);
}

void main() {
    vec3 direction = normalize(ray);
    float D = max(length(toCenter), 1.0001);
    vec3 outward = -normalize(toCenter);
    float inwardCos = -dot(direction, outward);
    vec3 across = direction + outward * inwardCos;
    float sine = max(length(across), 1e-5);
    vec3 sideways = across / sine;

    float b = D * sine;
    float l = sqrt(D * D - 1.0);
    float dl = -inwardCos;
    float phi = 0.0;
    for (int i = 0; i < 50; i++) {
        float r2 = l * l + 1.0;
        if (r2 > 900.0 && l * dl > 0.0) break;  // lejos y alejandose: ya va recto
        // Runge-Kutta de cuarto orden: l'' = b^2 l / r^4, phi' = b / r^2.
        float h = 0.35 * sqrt(r2);
        float a1 = pull(l, b), l2 = l + 0.5 * h * dl;
        float v2 = dl + 0.5 * h * a1, a2 = pull(l2, b), l3 = l + 0.5 * h * v2;
        float v3 = dl + 0.5 * h * a2, a3 = pull(l3, b), l4 = l + h * v3;
        float v4 = dl + h * a3, a4 = pull(l4, b);
        phi += h * b / 6.0 * (1.0 / r2 + 2.0 / (l2 * l2 + 1.0) + 2.0 / (l3 * l3 + 1.0) + 1.0 / (l4 * l4 + 1.0));
        l += h / 6.0 * (dl + 2.0 * v2 + 2.0 * v3 + v4);
        dl += h / 6.0 * (a1 + 2.0 * a2 + 2.0 * a3 + a4);
    }

    vec3 radial = cos(phi) * outward + sin(phi) * sideways;
    vec3 around = -sin(phi) * outward + cos(phi) * sideways;
    vec3 final = normalize(radial * abs(dl) + around * b / sqrt(l * l + 1.0));
    final = mat3(frameX, frameY, frameZ) * final;
    vec3 dx = dFdx(final), dy = dFdy(final);
    vec3 here = sampleSky(skyHere, final, dx, dy);
    vec3 there = sampleSky(skyThere, final, dx, dy);
    bool crossed = l < 0.0;
    finalColor = vec4(crossed ? there : here, 1.0);
    // De cerca no tapa nada: la nave puede ir ya del otro lado.
    gl_FragDepth = crossed && D > 1.4 ? depthOf(direction, D - 1.0) : 1.0;
}

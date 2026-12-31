#version 330

// Agujero de gusano con Saturno a un lado: un cilindro de semilongitud a (tunnel) con una
// boca de Ellis en cada extremo. Longitudes en radios de la garganta (rho = 1). Cada rayo se
// sigue en su plano:
//     r = 1 si |l| <= a,  r^2 = (|l| - a)^2 + 1 fuera
//     l'' = b^2 r' / r^3,  phi' = b / r^2
// con l' = cos(psi) y b = r sin(psi) al empezar. l > 0 es el lado de la camara. Con a = 0
// es el gusano de Ellis.
uniform samplerCube skyHere;   // del lado de la camara
uniform samplerCube skyThere;
uniform vec3 frameX;           // de los ejes de este lado a los del universo de Saturno
uniform vec3 frameY;
uniform vec3 frameZ;
uniform int home;              // la camara esta en el universo de Saturno
uniform float tunnel;          // semilongitud del cilindro
uniform float depth;           // l de la camara
uniform vec4 saturn;           // posicion respecto a la garganta y radio, en ese universo

#include "lens.glsl"
#include "saturn.glsl"

const float PIXEL = 0.0016;  // radianes
const float FACE = 1024.0;   // pixeles de cada cara del cielo

// Lo que l sobresale del cilindro, con su signo.
float beyond(float l) {
    return l - clamp(l, -tunnel, tunnel);
}

float squareRadius(float l) {
    float x = beyond(l);
    return x * x + 1.0;
}

// r' / r^3 = x / r^4
float pull(float l, float b) {
    float x = beyond(l), r2 = x * x + 1.0;
    return b * b * x / (r2 * r2);
}

// Donde el cielo se ve comprimido usa una reduccion ya promediada: no parpadea.
vec3 skyLight(samplerCube sky, vec3 direction, float footprint) {
    return textureLod(sky, direction, clamp(log2(footprint * FACE / 1.5708), 0.0, 6.0)).rgb;
}

void main() {
    vec3 direction = normalize(ray);
    mat3 frame = mat3(frameX, frameY, frameZ);
    float D = max(sqrt(squareRadius(depth)), 1.0001);
    vec3 outward = -normalize(toCenter);
    float inwardCos = -dot(direction, outward);
    vec3 across = direction + outward * inwardCos;
    float sine = max(length(across), 1e-5);
    vec3 sideways = across / sine;

    float b = D * sine;
    float l = depth;
    float dl = -inwardCos;
    float phi = 0.0;
    float coil = 0.0;  // la parte de phi recorrida en el cilindro

    vec3 color = vec3(0.0);
    float open = 1.0;
    float hit = -1.0;       // en linea recta desde la camara, si no cruza la garganta
    float travelled = 0.0;
    vec3 from = outward * D;

    for (int i = 0; i < 60; i++) {
        if (abs(l) < tunnel) {
            // Dentro del cilindro nada lo desvia: avanza en helice hasta la boca.
            if (abs(dl) < 1e-4) dl = dl < 0.0 ? -1e-4 : 1e-4;
            float mouth = dl > 0.0 ? tunnel : -tunnel;
            float span = (mouth - l) / dl;
            phi += b * span;
            coil += b * span;
            travelled += span;
            l = mouth;
            from = cos(phi) * outward + sin(phi) * sideways;
        }
        float r2 = squareRadius(l);
        if (r2 > 900.0 && l * dl > 0.0) break;  // lejos y alejandose: ya va recto
        float h = 0.35 * sqrt(r2);
        float a1 = pull(l, b), l2 = l + 0.5 * h * dl;
        float v2 = dl + 0.5 * h * a1, a2 = pull(l2, b), l3 = l + 0.5 * h * v2;
        float v3 = dl + 0.5 * h * a2, a3 = pull(l3, b), l4 = l + h * v3;
        float v4 = dl + h * a3, a4 = pull(l4, b);
        float next = l + h / 6.0 * (dl + 2.0 * v2 + 2.0 * v3 + v4);
        phi += h * b / 6.0 * (1.0 / r2 + 2.0 / squareRadius(l2) + 2.0 / squareRadius(l3) + 1.0 / squareRadius(l4));
        dl += h / 6.0 * (a1 + 2.0 * a2 + 2.0 * a3 + a4);

        vec3 to = (cos(phi) * outward + sin(phi) * sideways) * sqrt(squareRadius(next));
        // El tramo entero esta en el universo de Saturno.
        if (l * next > 0.0 && (l > 0.0) == (home == 1)) {
            vec3 step = to - from;
            float span = length(step);
            float near = seeSaturn((frame * from - saturn.xyz) / saturn.w, frame * (step / span), span / saturn.w,
                                   travelled / saturn.w, PIXEL, color, open);
            if (near >= 0.0 && hit < 0.0 && l > 0.0) hit = length(from + step / span * near * saturn.w - outward * D);
            if (open < 0.02) break;
        }
        travelled += h;
        from = to;
        l = next;
    }

    vec3 radial = cos(phi) * outward + sin(phi) * sideways;
    vec3 around = -sin(phi) * outward + cos(phi) * sideways;
    vec3 final = normalize(radial * abs(dl) + around * b / sqrt(squareRadius(l)));
    vec3 seen = frame * final;
    float footprint = clamp(max(length(dFdx(final)), length(dFdy(final))), 1e-5, 0.2);
    float sweep = min(fwidth(coil), 6.2832);  // vuelta que abarca el pixel
    bool crossed = l < 0.0;
    bool arrives = crossed != (home == 1);  // termina en el universo de Saturno
    // Mas alla solo quedan imagenes de Saturno menores que un pixel, que parpadearian.
    float clear = crossed && arrives ? 1.0 - smoothstep(0.15, 0.9, sweep) : 1.0;
    color *= clear;
    open = mix(1.0, open, clear);
    if (open >= 0.02) {
        if (arrives && clear > 0.0) {
            vec3 before = color;
            float opening = open;
            float near = seeSaturn((frame * from - saturn.xyz) / saturn.w, seen, 1e9, travelled / saturn.w, PIXEL, color, open);
            color = mix(before, color, clear);
            open = mix(opening, open, clear);
            if (near >= 0.0 && hit < 0.0 && !crossed) hit = length(from + final * near * saturn.w - outward * D);
            // El Sol, visto a mas de mil millones de kilometros.
            float away = length(seen - sun);
            color += clear * open * (vec3(14.0, 13.0, 11.5) * smoothstep(0.0042, 0.0030, away) + vec3(1.0, 0.9, 0.75) * 0.35 * exp(-away * 45.0));
        }
        if (crossed && tunnel > 0.0 && sweep > 0.1) {
            // Junto al borde de un tunel largo caben imagenes enteras en un pixel: las promedia.
            float end = phi + atan(b / sqrt(squareRadius(l)), abs(dl));
            vec3 sum = vec3(0.0);
            for (int i = 0; i < 16; i++) {
                float angle = end + sweep * ((float(i) + 0.5) / 16.0 - 0.5);
                sum += skyLight(skyThere, frame * (cos(angle) * outward + sin(angle) * sideways), max(sweep / 16.0, 0.01));
            }
            color += open * sum / 16.0;
        } else {
            color += open * (crossed ? skyLight(skyThere, seen, footprint) : skyLight(skyHere, seen, footprint));
        }
    }
    finalColor = vec4(color, 1.0);
    // De cerca no tapa nada: la nave puede ir ya del otro lado.
    if (crossed) hit = D > 1.4 ? D - 1.0 : -1.0;
    gl_FragDepth = hit < 0.0 ? 1.0 : depthOf(direction, hit);
}

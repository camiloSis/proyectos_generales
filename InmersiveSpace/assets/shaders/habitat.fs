#version 330

in vec3 local;
in vec3 normal;
in vec4 tint;
flat in int material;  // debe coincidir con Habitat.cpp

uniform vec3 eye;
uniform float time;
uniform int standing;      // 1: la persona, en sus propios ejes
uniform vec3 spots[48];    // arco, eje y radio de cada sombra

out vec4 finalColor;

#include "noise.glsl"

const int GROUND = 1, LEAF = 2, NET = 3, LAMP = 4, PANE = 5;
const float R = 50.0;
const float BASE = 27.43, MOUND = 18.44;

float ring(float d, float r, float soft) {
    return 1.0 - smoothstep(r - soft, r + soft, d);
}

vec3 ground(vec2 p) {
    float soft = max(length(fwidth(p)) * 0.6, 0.015);
    float d = length(p);
    // a va hacia la primera base y b hacia la tercera.
    float a = (p.x + p.y) * 0.70711, b = (p.x - p.y) * 0.70711;
    float fine = noise(vec3(p * 9.0, 0.0)), broad = noise(vec3(p * 0.35, 4.0));
    float detail = 1.0 - smoothstep(0.05, 0.5, soft);

    bool field = a > -14.0 && b > -14.0 && d < 95.0;
    vec3 grass = field ? vec3(0.085, 0.22, 0.045) : vec3(0.10, 0.20, 0.05);
    grass *= 0.8 + 0.4 * broad;
    if (field) grass *= 1.0 + 0.16 * smoothstep(-soft, soft, abs(fract(p.x / 12.0) - 0.5) * 12.0 - 3.0) - 0.08;
    grass *= mix(1.0, 0.7 + 0.6 * fine, detail);
    vec3 dirt = vec3(0.36, 0.19, 0.095) * (0.88 + 0.2 * broad) * mix(1.0, 0.86 + 0.28 * fine, detail);

    // Tierra del cuadro, con el cesped interior y las lineas.
    float bare = 0.0;
    if (a > -3.0 && b > -3.0) {
        bare = ring(length(p - vec2(MOUND, 0.0)), 28.96, soft);
        vec2 q = vec2(a, b);
        float inner = min(min(a, b) - 1.6, BASE - 1.6 - max(a, b));
        for (int i = 0; i < 3; ++i) {
            vec2 corner = vec2(i < 2 ? BASE : 0.0, i > 0 ? BASE : 0.0);
            inner = min(inner, length(q - corner) - 4.0);
        }
        bare *= 1.0 - smoothstep(-soft, soft, inner);
    }
    bare = max(bare, ring(d, 3.96, soft));
    bare = max(bare, ring(length(p - vec2(MOUND, 0.0)), 2.74, soft));
    if (min(a, b) > -3.0) bare = max(bare, smoothstep(91.0 - soft, 91.0 + soft, d) * ring(d, 95.0, soft));
    vec3 color = mix(grass, dirt, bare);

    float width = max(0.051, soft * 0.7);
    float faint = 0.051 / width;
    if (min(a, b) > 0.6 - soft || d < 95.0) {
        float line = 0.0;
        if (a > 0.9 && d < 95.0) line = max(line, ring(abs(b), width, soft * 0.6));
        if (b > 0.9 && d < 95.0) line = max(line, ring(abs(a), width, soft * 0.6));
        // Cajas de bateo.
        vec2 box = abs(vec2(p.x, abs(p.y) - 1.06)) - vec2(0.91, 0.61);
        line = max(line, ring(abs(max(box.x, box.y)), width, soft * 0.6));
        color = mix(color, vec3(0.86), line * faint);
    }

    // Caminos del pueblo: tres a lo largo del giro y dos que los cruzan.
    if (d > 102.0 || p.x < -17.0) {
        float path = min(min(abs(p.y), abs(abs(p.y) - 38.0)), min(abs(p.x + 44.0), abs(p.x + 111.0)));
        if (abs(p.y) > 70.0) path = 9.0;
        float paved = ring(path, 1.5, soft);
        color = mix(color, vec3(0.34, 0.32, 0.29) * (0.9 + 0.2 * fine), paved);
    }
    return color;
}

void main() {
    if (material == LAMP) {
        finalColor = vec4(tint.rgb * 1.5, 1.0);
        return;
    }
    vec3 view = normalize(eye - local);
    vec3 n = normalize(normal);
    float r = length(local.xy);
    vec3 up = vec3(-local.xy / max(r, 0.001), 0.0);
    if (standing == 0 && dot(n, view) < 0.0) n = -n;
    if (standing == 1) up = vec3(0.0, 1.0, 0.0);

    vec3 color = tint.rgb * tint.rgb;
    float shade = 1.0;
    if (material == GROUND) {
        n = up;
        vec2 p = vec2(R * atan(local.x, -local.y), local.z);
        color = ground(p);
        // La lampara esta justo encima: la sombra cae alrededor del pie.
        for (int i = 0; i < 48; ++i) {
            vec2 gap = p - spots[i].xy;
            gap.x -= 314.159 * round(gap.x / 314.159);
            float reach = spots[i].z;
            shade = min(shade, mix(0.42, 1.0, smoothstep(reach * 0.55, reach * 1.15, length(gap))));
        }
    } else if (material == LEAF) {
        color *= 0.55 + 0.9 * noise(local * 3.1);
        n = normalize(n + 0.7 * (vec3(noise(local * 4.0), noise(local * 4.0 + 7.0), noise(local * 4.0 + 13.0)) - 0.5));
    } else if (material == NET) {
        vec2 mesh = vec2(R * atan(local.x, -local.y) * 0.8 + local.z, r) * 5.0;
        float wide = max(fwidth(mesh.x), fwidth(mesh.y));
        vec2 gap = abs(fract(mesh) - 0.5);
        // De lejos los hilos no se distinguen: queda un velo.
        float thread = step(0.43, max(gap.x, gap.y));
        if (wide > 0.5) thread = step(0.8, hash(vec3(gl_FragCoord.xy, 1.0)));
        if (thread < 0.5) discard;
    }

    // Luz larga y difusa desde el eje, mas la que devuelven el suelo y las paredes.
    float facing = dot(n, up);
    vec3 light = vec3(1.55, 1.48, 1.36) * pow(max(0.5 + 0.5 * facing, 0.0), 1.6);
    light += vec3(0.20, 0.23, 0.21);
    vec3 lit = color * light * shade;
    if (material == PANE) {
        float edge = pow(1.0 - max(dot(n, view), 0.0), 3.0);
        lit += vec3(0.35, 0.42, 0.46) * (0.25 + 0.75 * edge);
    }
    if (standing == 0) lit = mix(vec3(0.50, 0.58, 0.63), lit, exp(-distance(eye, local) / 1100.0));
    // De luz lineal a pantalla, aproximado.
    finalColor = vec4(sqrt(max(lit, 0.0)), 1.0);
}

#version 330

in vec3 place;
in vec3 local;
in vec3 normal;
in vec3 localNormal;
in vec4 tint;
flat in int material;  // debe coincidir con RingShip.cpp

uniform vec3 sun;
uniform vec3 planet;
uniform vec3 eye;
uniform float time;
uniform float shown;

out vec4 finalColor;

#include "noise.glsl"

const int GLASS = 1, DARK = 2, PANEL = 3, BEACON = 4;
const float RING = 14.88;

// Juntas entre planchas: 1 en la linea.
float seams(vec2 p, float footprint) {
    vec2 edge = abs(fract(p) - 0.5);
    float line = smoothstep(0.5 - 0.014 - footprint, 0.5 - 0.004, max(edge.x, edge.y));
    return line * (1.0 - smoothstep(0.02, 0.2, footprint));
}

void main() {
    // Aparece y desaparece punto a punto: no necesita orden de dibujo.
    if (shown < 1.0 && fract(sin(dot(floor(gl_FragCoord.xy), vec2(12.9898, 78.233))) * 43758.5453) >= shown) discard;
    vec3 view = normalize(eye - place);
    vec3 n = normalize(normal);
    if (dot(n, view) < 0.0) n = -n;  // las piezas son cerradas: solo se ven por fuera

    if (material == GLASS) {
        float flicker = 0.75 + 0.5 * hash(floor(local * 1.7));
        finalColor = vec4(tint.rgb * 1.5 * flicker, 1.0);
        return;
    }
    if (material == BEACON) {
        float beat = exp(-8.0 * fract(time * 0.7));
        finalColor = vec4(tint.rgb * (0.25 + 5.0 * beat), 1.0);
        return;
    }

    // Coordenadas sobre el casco: a lo largo del aro, a lo largo del eje y hacia fuera.
    float r = length(local.xy);
    vec3 hull = r > 11.0 ? vec3(atan(local.y, local.x) * RING, local.z, r) : local;
    vec3 facing = abs(localNormal);
    vec3 turned = r > 11.0 ? vec3(abs(dot(localNormal.xy, vec2(-local.y, local.x) / r)), facing.z, abs(dot(localNormal.xy, local.xy / r))) : facing;
    vec2 p = turned.x > max(turned.y, turned.z) ? hull.yz : turned.y > turned.z ? hull.xz : hull.xy;
    float footprint = max(length(dFdx(p)), length(dFdy(p)));
    vec3 color = tint.rgb * tint.rgb;  // a luz lineal, aproximada
    float gloss = 24.0, shine = 0.25;
    if (material == PANEL) {
        color *= 1.0 - 0.5 * seams(p * vec2(1.6, 1.6), footprint * 1.6);
        gloss = 90.0;
        shine = 0.9;
    } else if (material != DARK) {
        color *= 0.86 + 0.22 * hash(vec3(floor(p * 1.1 + 0.5), 3.0));
        color *= 0.92 + 0.16 * noise(hull * 2.3);
        color *= 1.0 - 0.4 * seams(p * 0.8, footprint * 0.8);
    }

    float lit = max(dot(n, sun), 0.0);
    vec3 light = vec3(1.55, 1.48, 1.36) * lit;
    light += vec3(0.30, 0.25, 0.17) * max(0.35 + 0.65 * dot(n, planet), 0.0);  // luz devuelta por Saturno
    light += vec3(0.045, 0.05, 0.065);
    float glint = pow(max(dot(n, normalize(sun + view)), 0.0), gloss) * shine * step(0.001, lit);
    finalColor = vec4(color * light + vec3(1.0, 0.95, 0.88) * glint, 1.0);
}

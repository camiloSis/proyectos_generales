#version 330

// Discos planos: 0 anillos de planeta, 1 ondas de un pulsar.
in vec3 local;
in vec3 world;
in vec3 normal;

uniform vec3 viewPosition;
uniform vec4 colDiffuse;
uniform vec3 center;
uniform vec3 sunDirection;
uniform float time;
uniform float inner;   // radio interior como fraccion del exterior
uniform float outer;   // radio exterior en unidades del mundo
uniform int mode;

out vec4 finalColor;

#include "noise.glsl"

vec4 rings(float r) {
    float d = r * 2.27;  // radios de Saturno: B de 1.53 a 1.95, Cassini, A de 2.03 a 2.27
    float grooves = 0.75 + 0.25 * noise(vec3(d * 55.0, 0.0, 0.0));
    float density = 0.22 * smoothstep(1.24, 1.3, d) + 0.68 * smoothstep(1.51, 1.55, d);
    density *= 1.0 - 0.93 * smoothstep(1.94, 1.96, d) * (1.0 - smoothstep(2.01, 2.03, d));
    density *= 1.0 - 0.3 * smoothstep(2.02, 2.04, d);
    density *= 1.0 - smoothstep(2.25, 2.27, d);

    // Sombra del planeta sobre los anillos.
    vec3 p = world - center;
    float along = dot(p, sunDirection);
    float away = length(p - sunDirection * along);
    float planet = outer / 2.27;
    float shadow = along < 0.0 ? smoothstep(planet * 0.97, planet * 1.03, away) : 1.0;
    return vec4(colDiffuse.rgb * grooves * (0.08 + 0.92 * shadow), density * grooves);
}

vec4 ripples(float r, float angle) {
    float wave = pow(0.5 + 0.5 * sin(r * 34.0 - time * 1.6), 3.0);
    float wisps = 0.5 + 0.9 * noise(vec3(cos(angle) * 3.0, sin(angle) * 3.0, r * 9.0 - time * 0.4));
    float edge = smoothstep(inner, inner + 0.12, r) * (1.0 - smoothstep(0.55, 1.0, r));
    return vec4(colDiffuse.rgb * (0.3 + wave) * wisps, edge * colDiffuse.a);
}

void main() {
    float r = length(local.xz);
    if (r > 1.0 || r < inner) discard;
    float angle = atan(local.z, local.x);
    finalColor = mode == 0 ? rings(r) : ripples(r, angle);
}

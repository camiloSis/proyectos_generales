#version 330

in vec3 place;
in vec2 base;

uniform vec3 eye;
uniform vec2 origin;  // de la rejilla, para que la espuma no salte al recentrar

out vec4 finalColor;

#include "waves.glsl"
#include "watersky.glsl"

float ripples(vec2 p) {
    return noise(vec3(p * 0.33, time * 0.9)) + 0.5 * noise(vec3(p * 0.85 + 9.0, time * 1.4));
}

// Encaje de espuma: el borde entre remolinos, no las manchas.
float foamLace(vec2 p) {
    p += 1.6 * vec2(noise(vec3(p * 0.4, time * 0.2)), noise(vec3(p * 0.4 + 31.0, time * 0.2)));
    float veil = 1.0 - abs(2.0 * noise(vec3(p * 0.6, time * 0.25)) - 1.0);
    float thread = 1.0 - abs(2.0 * noise(vec3(p.yx * 1.5 + 17.0, time * 0.4)) - 1.0);
    float grain = noise(vec3(p * 4.5, time * 0.5));
    return veil * 0.45 + thread * 0.35 + grain * 0.20;
}

void main() {
    vec3 toEye = eye - place;
    float away = length(toEye);
    vec3 view = toEye / away;
    float footprint = max(length(dFdx(base)), length(dFdy(base)));
    Water water = waterAt(base, footprint);
    vec3 normal = water.normal;

    // Rizos: solo donde un pixel alcanza a verlos.
    vec2 p = base + origin;
    float fine = 1.0 - smoothstep(0.25, 1.4, footprint);
    if (fine > 0.0) {
        float here = ripples(p);
        vec2 tilt = vec2(ripples(p + vec2(0.35, 0.0)) - here, ripples(p + vec2(0.0, 0.35)) - here) / 0.35;
        normal = normalize(normal - vec3(tilt.x, 0.0, tilt.y) * 0.32 * fine);
    }
    float facing = max(dot(normal, view), 0.0);
    // Lejos, cada pixel junta muchas pendientes: el reflejo se suaviza.
    float rough = smoothstep(1.0, 25.0, footprint);
    float mirror = 0.02 + 0.98 * pow(1.0 - facing, 5.0) * mix(1.0, 0.55, rough);
    vec3 bounced = reflect(-view, normal);
    bounced = normalize(vec3(bounced.x, abs(bounced.y) + 0.12 * rough, bounced.z));
    vec3 reflection = cloudySky(bounced, 3);
    float glint = max(dot(bounced, sun), 0.0);
    reflection += vec3(1.0, 0.80, 0.55) * (pow(glint, 420.0) * 5.0 * fine + pow(glint, 40.0) * 0.45);

    // La luz atraviesa las crestas.
    float thin = clamp(water.moved.y / 7.0 + 0.25, 0.0, 1.0) * 0.55 + water.swell * 0.45;
    float through = pow(max(dot(-view, normalize(sun + normal * 0.4)), 0.0), 3.0);
    vec3 body = vec3(0.030, 0.108, 0.125) + vec3(0.040, 0.165, 0.155) * thin * (0.45 + 1.6 * through);
    body *= 0.75 + 0.45 * max(dot(normal, sun), 0.0);
    vec3 color = mix(body, reflection, mirror);

    // Espuma donde la superficie se aprieta y en lo alto de la ola gigante.
    float blur = smoothstep(0.6, 5.0, footprint);
    float lace = mix(foamLace(p), 0.5, blur);
    float patches = noise(vec3(p * 0.045, time * 0.05));
    float foam = smoothstep(0.62, 0.22, water.squeeze + (lace - 0.5) * 0.7) * smoothstep(0.25, 0.65, patches);
    foam += smoothstep(0.56, 0.78, lace) * smoothstep(0.5, 0.8, patches) * 0.32;
    if (water.swell > 0.02) {
        // Vetas que bajan por la pared.
        vec2 wall = vec2(dot(vec2(-giant.y, giant.x), p), water.ahead);
        float veins = noise(vec3(wall * vec2(0.05, 0.010), time * 0.2)) * 0.6 + noise(vec3(wall * vec2(0.17, 0.025), 4.0)) * 0.4;
        float crest = smoothstep(0.70, 0.95, water.swell + (veins - 0.5) * 0.45);
        float streaks = smoothstep(0.52, 0.78, veins) * smoothstep(0.10, 0.55, water.swell) * 0.55;
        foam = max(foam, max(crest * (0.70 + 0.5 * lace), streaks * (0.6 + 0.6 * lace)));
    }
    vec3 white = vec3(0.60, 0.65, 0.66) * (0.70 + 0.40 * max(dot(normal, sun), 0.0));
    color = mix(color, white, clamp(foam, 0.0, 0.92));

    float fog = 1.0 - exp(-pow(away / 3600.0, 1.35));
    finalColor = vec4(mix(color, haze(-view), fog), 1.0);
}

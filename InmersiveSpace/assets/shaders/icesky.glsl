// Cielo y niebla del planeta de hielo.
#include "noise.glsl"

uniform vec3 sun;  // direccion hacia la luz

vec3 haze(vec3 d) {
    float toward = max(dot(d, sun), 0.0);
    return vec3(0.47, 0.53, 0.59) + vec3(0.15, 0.12, 0.07) * pow(toward, 4.0);
}

vec3 icySky(vec3 d) {
    float y = max(d.y, 0.0);
    vec3 color = mix(haze(d), vec3(0.23, 0.33, 0.47), smoothstep(0.03, 0.75, y));
    // Velos altos, quietos.
    vec2 p = d.xz / (y + 0.18);
    float veil = noise(vec3(p * vec2(1.3, 3.1), 2.0)) * 0.6 + noise(vec3(p * vec2(3.2, 8.0) + 7.0, 5.0)) * 0.4;
    color = mix(color, vec3(0.62, 0.66, 0.70), smoothstep(0.45, 0.85, veil) * smoothstep(0.05, 0.35, y) * 0.55);
    // Los cristales de hielo forman un halo a 22 grados del sol.
    float angle = degrees(acos(clamp(dot(d, sun), -1.0, 1.0)));
    color += vec3(1.0, 0.93, 0.82) * (0.10 * exp(-pow((angle - 22.5) / 1.3, 2.0)) + 0.30 * exp(-angle * 0.22));
    return color + vec3(1.0, 0.95, 0.86) * 2.6 * smoothstep(1.7, 1.2, angle);
}

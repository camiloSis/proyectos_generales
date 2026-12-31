// Cielo nublado del planeta de agua.
#include "noise.glsl"

uniform vec3 sun;    // direccion hacia la luz
uniform float time;

float clouds(vec2 p, int octaves) {
    float sum = 0.0, size = 0.5;
    for (int i = 0; i < octaves; i++) {
        sum += size * noise(vec3(p, time * 0.012 + float(i) * 7.0));
        p = mat2(1.6, 1.2, -1.2, 1.6) * p;
        size *= 0.5;
    }
    return sum;
}

// Bruma del horizonte: en ella se pierden el mar y el cielo.
vec3 haze(vec3 d) {
    float toward = max(dot(normalize(vec3(d.x, 0.001, d.z)), normalize(vec3(sun.x, 0.0, sun.z))), 0.0);
    return vec3(0.42, 0.485, 0.52) + vec3(0.17, 0.12, 0.06) * pow(toward, 5.0);
}

vec3 cloudySky(vec3 d, int octaves) {
    float y = max(d.y, 0.0);
    vec3 color = mix(haze(d), vec3(0.17, 0.25, 0.33), smoothstep(0.0, 0.7, y));
    float cover = clouds(d.xz / (y + 0.14) * 1.1 + time * vec2(0.012, 0.005), octaves);
    float glow = pow(max(dot(d, sun), 0.0), 7.0);
    vec3 cloud = mix(vec3(0.24, 0.29, 0.33), vec3(0.60, 0.63, 0.64), smoothstep(0.32, 0.66, cover)) + vec3(0.17, 0.12, 0.06) * glow;
    return mix(color, cloud, smoothstep(0.015, 0.22, y) * smoothstep(0.25, 0.5, cover) * 0.85);
}

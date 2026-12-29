// Fotosfera de una estrella: granulacion, manchas y borde oscurecido.
#include "noise.glsl"

// point: en la esfera unidad. mu: coseno entre la superficie y la mirada.
vec3 starSurface(vec3 point, float mu, vec3 tint, float cells, float activity, float time) {
    vec3 p = point * cells;
    vec3 flow = vec3(noise(p * 0.5 + time * 0.05), noise(p * 0.5 + 7.3), noise(p * 0.5 - time * 0.04));
    float grain = noise(p + flow * 1.6 + vec3(0.0, time * 0.06, 0.0)) * 0.6
                + noise(p * 2.3 + flow * 2.0 - vec3(time * 0.09)) * 0.4;
    float spotScale = 2.0 + cells * 0.35;  // manchas chicas si las celdas lo son
    float cracks = 1.0 - smoothstep(0.0, 0.22, abs(grain - 0.5));  // borde oscuro entre celdas
    float spots = smoothstep(0.73, 0.84, noise(point * spotScale + 11.0) * 0.85 + grain * 0.15) * min(activity * 1.6, 1.0);
    float contrast = 0.08 + 0.45 * activity;

    // El borde del disco se ve mas oscuro y rojizo que el centro.
    float limb = 0.35 + 0.65 * pow(mu, 0.55);
    vec3 cool = tint * tint;
    vec3 hot = mix(tint, vec3(1.0), 0.4);
    vec3 color = mix(cool, hot, clamp(limb * (0.55 + grain * 0.9) - cracks * contrast * 0.35, 0.0, 1.0));
    color *= limb * (1.08 - 0.05 * activity - cracks * contrast * 0.4 + (grain - 0.5) * contrast);
    color *= 1.0 - 0.7 * spots;
    return color;
}

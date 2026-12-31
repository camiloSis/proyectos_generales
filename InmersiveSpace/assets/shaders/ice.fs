#version 330

in vec3 place;
in vec3 pattern;
in vec3 up;
in vec2 hollow;

uniform vec3 eye;
uniform int cloud;
uniform float viewRadius;

out vec4 finalColor;

#include "icesky.glsl"

// Relieve fino: ondas que deja el viento en la nieve.
float drifts(vec3 p) {
    vec2 q = p.xz + 3.0 * vec2(noise(p * 0.05), noise(p * 0.05 + 20.0));
    return noise(vec3(q * vec2(0.10, 0.34), p.y * 0.05)) * 0.7 + noise(vec3(q * vec2(0.45, 1.25), 3.0)) * 0.3;
}

void main() {
    vec3 toEye = eye - place;
    float away = length(toEye);
    vec3 view = toEye / away;
    vec3 n = normalize(up);
    float footprint = max(length(dFdx(pattern)), length(dFdy(pattern)));
    float fine = 1.0 - smoothstep(0.5, 3.0, footprint);

    // Nieve donde se sostiene; hielo desnudo en lo empinado.
    float patches = mix(0.5, noise(pattern * 0.035), 1.0 - smoothstep(8.0, 28.0, footprint));
    float steep = 1.0 - n.y;
    float bare = cloud == 1 ? 0.35 : smoothstep(0.16, 0.34, steep + (patches - 0.5) * 0.22);
    if (fine > 0.0) {
        float e = 0.45;
        float here = drifts(pattern);
        vec3 slope = vec3(drifts(pattern + vec3(e, 0, 0)) - here, 0.0, drifts(pattern + vec3(0, 0, e)) - here) / e;
        n = normalize(n - slope * 0.55 * fine * (1.0 - 0.7 * bare) * smoothstep(0.55, 0.9, n.y));
    }

    // Estratos y vetas del hielo.
    float layers = 0.5, cracks = 0.0;
    if (bare > 0.0) {
        float show = 1.0 - smoothstep(1.2, 6.0, footprint);
        float bend = noise(pattern * 0.03) * 5.0;
        layers = mix(0.5, noise(vec3(pattern.x * 0.02, pattern.y * 0.42 + bend, pattern.z * 0.02)), show);
        // Fracturas casi verticales, interrumpidas.
        vec3 q = pattern + 9.0 * vec3(noise(pattern * 0.06), 0.0, noise(pattern * 0.06 + 30.0));
        float seam = abs(noise(q * vec3(0.16, 0.012, 0.16) + 11.0) - 0.5);
        cracks = smoothstep(0.030, 0.0, seam) * smoothstep(0.45, 0.70, noise(pattern * 0.045 + 50.0)) * show;
    }
    vec3 snow = vec3(0.70, 0.745, 0.79);
    vec3 ice = mix(vec3(0.27, 0.43, 0.54), vec3(0.55, 0.68, 0.75), layers) * (1.0 - 0.38 * cracks);
    vec3 albedo = mix(snow, ice, bare * (cloud == 1 ? 0.75 : 1.0));

    float facing = dot(n, sun);
    float light = smoothstep(-0.25, 1.0, facing);  // la nieve difunde la luz
    // En las hondonadas llega menos cielo, y lo que llega es azul.
    float deep = clamp(hollow.x * 0.55 + hollow.y * 0.45, -0.6, 1.0);
    float open = 1.0 - 0.62 * max(deep, 0.0) + 0.18 * max(-deep, 0.0);
    vec3 ambient = mix(vec3(0.26, 0.34, 0.45), vec3(0.40, 0.46, 0.53), n.y * 0.5 + 0.5) * open;
    vec3 color = albedo * (ambient + vec3(0.98, 0.91, 0.79) * light * (0.6 + 0.4 * open));
    // Luz que atraviesa el hielo.
    float through = pow(max(dot(-view, sun), 0.0), 3.0) * (cloud == 1 ? 0.35 : 0.22 * bare);
    color += vec3(0.30, 0.52, 0.62) * through + vec3(0.03, 0.09, 0.12) * bare * (1.0 - light);
    // Brillo del hielo y destellos de la nieve.
    vec3 halfway = normalize(view + sun);
    color += vec3(1.0, 0.94, 0.84) * pow(max(dot(n, halfway), 0.0), 70.0) * 0.55 * bare;
    float near = 1.0 - smoothstep(0.03, 0.12, footprint);
    if (near > 0.0 && bare < 0.8) {
        float grain = hash(floor(pattern * 9.0) + floor(view * 24.0));
        color += vec3(0.9, 0.95, 1.0) * smoothstep(0.992, 1.0, grain) * near * light * (1.0 - bare);
    }

    // Niebla; en el borde de lo cargado es total, y asi los bloques nuevos no aparecen de golpe.
    float fog = 1.0 - exp(-pow(away / 900.0, 1.5));
    fog = max(fog, smoothstep(viewRadius * 0.72, viewRadius * 0.97, length(toEye.xz)));
    finalColor = vec4(mix(color, haze(-view), fog), 1.0);
}

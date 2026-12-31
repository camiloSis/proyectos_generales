#version 330

in vec3 place;
in vec3 local;
in vec3 normal;
in vec3 tint;
flat in int part;
flat in float hour;

uniform vec3 eye;
uniform float viewRadius;

out vec4 finalColor;

#include "abyss.glsl"

const vec3 LAMP = vec3(6.3, -1.3, -8.0);

void main() {
    vec3 toEye = eye - place;
    float away = length(toEye);
    // Lo que atraviesa la nave se deshace en puntos en vez de cortarse.
    float grain = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    if (smoothstep(3.0, 11.0, away) < grain) discard;
    vec3 view = toEye / away;
    vec3 n = normalize(normal);
    if (dot(n, view) < 0.0) n = -n;

    float course = clamp((hour - 12.5) / 7.0, -1.0, 1.0);  // del amanecer al atardecer
    float day = smoothstep(5.2, 7.5, hour) * (1.0 - smoothstep(17.6, 20.0, hour));
    float noon = 1.0 - course * course;
    vec3 sunColor = mix(vec3(1.0, 0.46, 0.18), vec3(1.0, 0.93, 0.80), smoothstep(0.0, 0.6, noon)) * day;
    float lampOn = max(smoothstep(17.8, 18.4, hour), 1.0 - smoothstep(0.6, 1.0, hour));
    lampOn = max(lampOn, smoothstep(5.8, 6.2, hour) * (1.0 - smoothstep(7.4, 7.9, hour)));

    vec3 color;
    if (part == 10) {  // cielo tras la ventana
        vec3 up = mix(vec3(0.012, 0.018, 0.050), vec3(0.28, 0.48, 0.80), day);
        vec3 low = mix(vec3(0.020, 0.026, 0.060), mix(vec3(1.05, 0.46, 0.18), vec3(0.62, 0.74, 0.88), smoothstep(0.1, 0.7, noon)), day);
        color = mix(low, up, smoothstep(-2.5, 4.5, local.y)) * 1.15;
    } else if (part == 11) {  // aristas
        color = tint * tint * 0.95;
    } else {
        vec3 albedo = pow(tint, vec3(1.45));
        if (part == 0 && local.y < -6.98 && n.y > 0.5) {  // tablas del piso
            float plank = local.x / 1.6;
            albedo *= 0.82 + 0.30 * fract(sin(floor(plank) * 12.9898) * 43758.5453);
            albedo *= 1.0 - 0.5 * smoothstep(0.46, 0.5, abs(fract(plank) - 0.5)) * (1.0 - smoothstep(60.0, 120.0, away));
        }
        bool inside = local.x > -12.0 && local.z > -10.0 && local.y > -7.05;
        vec3 light = mix(vec3(0.075, 0.090, 0.160), vec3(0.40, 0.40, 0.43), day);
        light *= 0.75 + 0.25 * n.y;
        if (inside) {
            // El sol entra por la ventana y dibuja su recuadro, que recorre el cuarto.
            vec3 sun = normalize(vec3(course * 1.25, 0.28 + 0.62 * noon, -1.0));
            vec2 hole = local.xy + sun.xy * (local.z + 10.0);
            vec2 edge = smoothstep(vec2(-0.18), vec2(0.18), vec2(4.0, 3.5) - abs(hole - vec2(3.0, 1.0)));
            float bars = smoothstep(0.05, 0.22, min(abs(hole.x - 3.0), abs(hole.y - 1.0)));
            light += sunColor * 1.9 * max(dot(n, sun), 0.0) * edge.x * edge.y * bars;
            light += sunColor * 0.42 * max(dot(n, normalize(vec3(3.0, 1.0, -10.0) - local)), 0.0);
            vec3 toLamp = LAMP - local;
            float gap = length(toLamp);
            light += vec3(1.0, 0.62, 0.30) * lampOn * (0.25 + 0.75 * max(dot(n, toLamp / gap), 0.0)) * 62.0 / (26.0 + gap * gap);
        }
        color = albedo * light * 1.25;
        if (part == 8) color += vec3(1.0, 0.66, 0.34) * 1.1 * lampOn;
        // El borde contra el vacio se ilumina apenas.
        color += abyss(view) * albedo * 1.2;
    }
    float fog = 1.0 - exp(-pow(away / 170.0, 1.7));
    fog = max(fog, smoothstep(viewRadius * 0.78, viewRadius, away));
    finalColor = vec4(mix(color, abyss(-view), fog), 1.0);
}

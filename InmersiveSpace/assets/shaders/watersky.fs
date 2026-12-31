#version 330

in vec3 ray;
out vec4 finalColor;

#include "watersky.glsl"

void main() {
    vec3 d = normalize(ray);
    vec3 color = cloudySky(d, 5);
    // Un agujero negro lejano hace de sol: sombra redonda y anillo de luz tras la bruma.
    vec3 side = normalize(cross(sun, vec3(0.16, 0.98, 0.0)));
    vec2 p = vec2(dot(d, side), dot(d, cross(side, sun))) / 0.062;
    if (dot(d, sun) > 0.0) {
        float r = length(p);
        float ring = exp(-pow((r - 1.12) / 0.13, 2.0));
        float belt = exp(-pow(p.y / 0.05, 2.0)) * smoothstep(3.1, 1.0, abs(p.x));
        float halo = 0.22 * exp(-max(r - 1.0, 0.0) * 1.1);
        color = mix(color, color * 0.10, smoothstep(1.05, 0.92, r));
        color += vec3(1.0, 0.82, 0.58) * (max(ring, belt) * 1.15 + halo * smoothstep(0.9, 1.1, r));
    }
    finalColor = vec4(color, 1.0);
    gl_FragDepth = 1.0;
}

#version 330

// Haces, chorros y llamas. x cruza el haz; y lo recorre desde la base.
in vec2 fragTexCoord;
in vec4 fragColor;

uniform float time;

out vec4 finalColor;

#include "noise.glsl"

void main() {
    float across = (fragTexCoord.x - 0.5) * 2.0;
    float along = fract(fragTexCoord.y);
    float turbulence = floor(fragTexCoord.y);  // 0: haz limpio; 1 o mas: chorro con nudos
    float core = exp(-across * across * 9.0);
    float halo = exp(-across * across * 2.5) * (1.0 - across * across);
    float gas = noise(vec3(across * 2.5, along * 9.0 - time * 1.7, 3.0)) * 0.7
              + noise(vec3(across * 5.0, along * 23.0 - time * 3.1, 9.0)) * 0.5;
    float pattern = mix(1.0, 0.25 + 1.4 * gas, min(turbulence, 1.0));
    float fade = pow(1.0 - along, 1.3);
    if (turbulence > 0.5) fade *= smoothstep(0.0, 0.07, along);  // el chorro nace poco a poco
    vec3 color = mix(fragColor.rgb, vec3(1.0), core * 0.6);
    finalColor = vec4(color * (1.0 + core * 0.8), clamp((core + halo * 0.45) * pattern * fade, 0.0, 1.0) * fragColor.a);
}

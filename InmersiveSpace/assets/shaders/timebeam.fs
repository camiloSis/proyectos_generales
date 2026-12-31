#version 330

in float along;
in float side;
in float strength;
flat in int axis;
flat in float seed;

uniform float flow;

out vec4 finalColor;

void main() {
    vec3 color = axis == 0 ? vec3(1.0, 0.62, 0.26) : axis == 1 ? vec3(0.30, 0.86, 0.90) : vec3(0.68, 0.55, 1.0);
    // Pulsos que viajan hacia el futuro.
    float t = fract(along / 60.0 * (axis == 2 ? -1.0 : 1.0) - flow + seed);
    float pulse = exp(-(1.0 - t) * 14.0) + exp(-t * 90.0);
    float core = exp(-side * side * 5.0);
    finalColor = vec4(color * core * (0.42 + 2.4 * pulse) * strength, 1.0);
}

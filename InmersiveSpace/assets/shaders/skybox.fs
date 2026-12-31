#version 330

in vec3 direction;

uniform samplerCube sky;
uniform vec3 sunDirection;
uniform float sunStrength;
uniform float brightness;  // las galaxias y nebulosas se aprecian mejor con fondo oscuro
uniform vec4 turn;         // cuaternion: del mundo al cielo
uniform vec3 tint;

out vec4 finalColor;

void main() {
    vec3 dir = normalize(direction);
    vec3 there = dir + 2.0 * cross(turn.xyz, cross(turn.xyz, dir) + turn.w * dir);
    vec3 color = texture(sky, there).rgb * tint * brightness;

    float angle = acos(clamp(dot(dir, sunDirection), -1.0, 1.0));
    float disc = 1.0 - smoothstep(0.022, 0.028, angle);
    float glow = 0.55 * exp(-angle * 22.0) + 0.16 * exp(-angle * 5.0);
    color += (vec3(3.0, 2.8, 2.4) * disc + vec3(1.0, 0.78, 0.5) * glow) * sunStrength;

    finalColor = vec4(color, 1.0);
}

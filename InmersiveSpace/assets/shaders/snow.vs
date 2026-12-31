#version 330

in vec3 vertexPosition;  // lugar del copo en el cubo, de 0 a 1
in vec2 vertexTexCoord;  // esquina

uniform mat4 mvp;
uniform vec3 eye;
uniform vec3 start;
uniform float range;
uniform vec3 streak;

out vec2 corner;
out float strength;

void main() {
    vec3 local = mod(vertexPosition * range + start, range) - 0.5 * range;
    float away = length(local);
    float size = 0.035 + 0.05 * fract(vertexPosition.x * 37.0);
    vec3 look = local / max(away, 0.01);
    float fast = length(streak);
    vec3 along = fast > 0.02 ? streak / fast : vec3(0.0, 1.0, 0.0);
    vec3 side = normalize(cross(look, along) + vec3(1e-5, 0.0, 0.0));
    vec3 up = normalize(cross(side, look));
    float seen = fast * length(cross(along, look));  // largo aparente
    vec3 p = eye + local + side * vertexTexCoord.x * size + up * vertexTexCoord.y * (size + 0.5 * seen);
    corner = vertexTexCoord;
    // Alargado, reparte su luz. Junto a la camara y en el borde del cubo se desvanece.
    strength = 0.75 * clamp(2.0 * size / (size + 0.5 * seen) + 0.16, 0.0, 1.0) * smoothstep(1.5, 6.0, away)
             * (1.0 - smoothstep(0.32 * range, 0.5 * range, away));
    gl_Position = mvp * vec4(p, 1.0);
}

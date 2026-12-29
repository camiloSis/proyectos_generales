#version 330

in vec2 fragTexCoord;

uniform sampler2D texture0;
uniform vec2 texel;

out vec4 finalColor;

void main() {
    // Promedio de 4 muestras: evita destellos al reducir el tamano.
    vec3 color = vec3(0.0);
    for (int i = 0; i < 4; i++) {
        vec2 offset = vec2((i & 1) * 2 - 1, (i >> 1) * 2 - 1);
        color += min(texture(texture0, fragTexCoord + offset * texel).rgb, vec3(6.0));
    }
    color *= 0.25;
    float peak = max(color.r, max(color.g, color.b));
    finalColor = vec4(color * smoothstep(0.7, 1.3, peak), 1.0);
}

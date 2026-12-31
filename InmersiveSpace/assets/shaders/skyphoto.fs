#version 330

// Foto de un objeto lejano sobre el cielo. Se suma a el, sin el gris del fondo de la
// foto y con el borde difuminado, para que no se note el recorte.
in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;

out vec4 finalColor;

void main() {
    vec3 color = max(texture(texture0, fragTexCoord).rgb - 0.05, 0.0) / 0.95;
    float edge = 1.0 - smoothstep(0.35, 1.0, length(fragTexCoord * 2.0 - 1.0));
    // Lo tenue se apaga antes que lo brillante: el borde sigue la forma del objeto.
    float light = max(color.r, max(color.g, color.b));
    edge *= smoothstep(0.0, 1.0, edge + 0.6 * light);
    finalColor = vec4(color * fragColor.rgb * edge, 1.0);
}

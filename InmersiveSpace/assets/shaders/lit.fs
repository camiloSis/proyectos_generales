#version 330

in vec2 uv;
in vec3 normal;
in vec3 toSun;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 seen = vec3(1.0);  // color y brillo con que llega su luz

out vec4 finalColor;

void main() {
    vec4 surface = texture(texture0, uv) * colDiffuse;
    vec3 n = normalize(normal);
    float sun = max(dot(n, normalize(toSun)), 0.0);
    // Luz tenue de las nebulosas, para distinguir las caras en sombra.
    float fill = 0.5 + 0.5 * n.y;
    vec3 light = mix(vec3(0.16, 0.13, 0.22), vec3(0.24, 0.26, 0.36), fill) + vec3(1.05, 1.0, 0.9) * sun;
    finalColor = vec4(surface.rgb * light * seen, surface.a);
}

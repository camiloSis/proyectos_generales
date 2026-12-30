#version 330

// Se queda con lo más brillante de la escena HDR.
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 paso;  // un píxel de la escena
uniform float exposicion;
uniform float umbral;
uniform float maximo;  // que una sola estrella no encienda media pantalla

void main() {
    vec3 suma = vec3(0.0);
    for (int i = 0; i < 4; i++) {
        vec2 lado = vec2((i & 1) == 0 ? -1.0 : 1.0, i < 2 ? -1.0 : 1.0);
        suma += min(texture(texture0, fragTexCoord + lado * paso).rgb * exposicion, vec3(maximo)) * 0.25;
    }
    float luz = max(dot(suma, vec3(0.2126, 0.7152, 0.0722)), 1e-5);
    finalColor = vec4(suma * max(luz - umbral, 0.0) / luz, 1.0);
}

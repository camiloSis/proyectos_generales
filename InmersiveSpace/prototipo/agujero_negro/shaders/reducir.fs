#version 330

// Reduce a la mitad con 13 lecturas: evita que las estrellas parpadeen en el resplandor.
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 paso;  // un píxel de la imagen de origen

vec3 leer(float x, float y) { return texture(texture0, fragTexCoord + paso * vec2(x, y)).rgb; }

void main() {
    vec3 suma = leer(0.0, 0.0) * 0.125;
    suma += (leer(-1.0, -1.0) + leer(1.0, -1.0) + leer(-1.0, 1.0) + leer(1.0, 1.0)) * 0.125;
    suma += (leer(-2.0, 0.0) + leer(2.0, 0.0) + leer(0.0, -2.0) + leer(0.0, 2.0)) * 0.0625;
    suma += (leer(-2.0, -2.0) + leer(2.0, -2.0) + leer(-2.0, 2.0) + leer(2.0, 2.0)) * 0.03125;
    finalColor = vec4(suma, 1.0);
}

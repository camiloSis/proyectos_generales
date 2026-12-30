#version 330

// Amplía un nivel del resplandor y lo mezcla con el nivel mayor.
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;  // nivel menor, ya acumulado
uniform sampler2D mayor;
uniform vec2 paso;           // un píxel del nivel menor
uniform float reparto;       // peso del halo amplio

vec3 leer(float x, float y) { return texture(texture0, fragTexCoord + paso * vec2(x, y)).rgb; }

void main() {
    vec3 suma = leer(0.0, 0.0) * 4.0;
    suma += (leer(-1.0, 0.0) + leer(1.0, 0.0) + leer(0.0, -1.0) + leer(0.0, 1.0)) * 2.0;
    suma += leer(-1.0, -1.0) + leer(1.0, -1.0) + leer(-1.0, 1.0) + leer(1.0, 1.0);
    finalColor = vec4(mix(texture(mayor, fragTexCoord).rgb, suma / 16.0, reparto), 1.0);
}

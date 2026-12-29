#version 330

// Cubre la pantalla y calcula la direccion de la mirada en cada esquina.
in vec3 vertexPosition;

uniform vec3 viewRight;  // ya multiplicados por la apertura de la camara
uniform vec3 viewUp;
uniform vec3 viewForward;

out vec3 ray;

void main() {
    vec2 corner = vertexPosition.xz;
    ray = viewForward + viewRight * corner.x + viewUp * corner.y;
    gl_Position = vec4(corner, 0.0, 1.0);
}

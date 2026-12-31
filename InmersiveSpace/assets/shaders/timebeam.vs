#version 330

in vec3 vertexPosition;     // x: a lo largo; y: lado
in mat4 instanceTransform;  // columna 0: eje y ritmo; columna 3: punto mas cercano a la camara

uniform mat4 mvp;
uniform vec3 eye;
uniform float reach;
uniform vec3 origin;

out float along;
out float side;
out float strength;
flat out int axis;
flat out float seed;

void main() {
    axis = int(instanceTransform[0].x + 0.5);
    seed = instanceTransform[0].y;
    vec3 direction = vec3(axis == 0, axis == 1, axis == 2);
    // Mas puntos cerca de la camara.
    float s = vertexPosition.x * abs(vertexPosition.x) * reach;
    vec3 center = instanceTransform[3].xyz + direction * s;
    vec3 toEye = eye - center;
    float away = length(toEye);
    vec3 across = cross(direction, toEye);
    across /= max(length(across), 1e-3);
    // Lejos nunca es mas fino que un pixel: en su lugar, pierde brillo.
    float natural = 0.16, width = max(natural, away * 0.0022);
    strength = natural / width * smoothstep(4.0, 22.0, away) * exp(-pow(away / 95.0, 1.5)) * (1.0 - smoothstep(0.75 * reach, reach, away));
    along = dot(direction, center + origin);
    side = vertexPosition.y;
    gl_Position = mvp * vec4(center + across * side * width, 1.0);
}

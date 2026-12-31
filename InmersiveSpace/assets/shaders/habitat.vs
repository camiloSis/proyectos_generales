#version 330

in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexTangent;  // w: material
in vec4 vertexColor;

uniform mat4 mvp;

out vec3 local;  // en los ejes de la estacion
out vec3 normal;
out vec4 tint;
flat out int material;

void main() {
    local = vertexPosition;
    normal = vertexNormal;
    tint = vertexColor;
    material = int(vertexTangent.w + 0.5);
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}

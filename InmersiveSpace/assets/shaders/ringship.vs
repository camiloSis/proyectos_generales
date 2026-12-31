#version 330

in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexTangent;  // w: material
in vec4 vertexColor;

uniform mat4 mvp;
uniform mat4 matModel;

out vec3 place;
out vec3 local;
out vec3 normal;
out vec3 localNormal;
out vec4 tint;
flat out int material;

void main() {
    local = vertexPosition;
    localNormal = vertexNormal;
    place = (matModel * vec4(vertexPosition, 1.0)).xyz;
    normal = mat3(matModel) * vertexNormal;
    tint = vertexColor;
    material = int(vertexTangent.w + 0.5);
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}

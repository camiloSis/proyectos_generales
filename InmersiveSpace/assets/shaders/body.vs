#version 330

// Comun a todos los cuerpos: planetas, estrellas, atmosferas y discos.
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;

uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;

out vec2 uv;
out vec3 local;
out vec3 world;
out vec3 normal;

void main() {
    uv = vertexTexCoord;
    local = vertexPosition;
    world = (matModel * vec4(vertexPosition, 1.0)).xyz;
    normal = mat3(matNormal) * vertexNormal;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}

#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;

uniform mat4 mvp;
uniform mat4 matNormal;
uniform vec3 sunDirection;

out vec2 uv;
out vec3 normal;
out vec3 toSun;

void main() {
    uv = vertexTexCoord;
    normal = mat3(matNormal) * vertexNormal;
    toSun = sunDirection;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}

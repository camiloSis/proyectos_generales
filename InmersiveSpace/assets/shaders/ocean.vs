#version 330

in vec3 vertexPosition;  // rejilla circular alrededor de la camara

uniform mat4 mvp;
uniform vec3 eye;
uniform float seaLevel;
uniform float gridStep;  // separacion entre vertices, por unidad de distancia

#include "waves.glsl"

out vec3 place;
out vec2 base;

void main() {
    base = vertexPosition.xz + eye.xz;
    Water water = waterAt(base, gridStep * length(vertexPosition.xz));
    place = vec3(base.x, seaLevel, base.y) + water.moved;
    gl_Position = mvp * vec4(place, 1.0);
}

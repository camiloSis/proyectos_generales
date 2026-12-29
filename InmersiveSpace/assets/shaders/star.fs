#version 330

in vec3 local;
in vec3 world;
in vec3 normal;

uniform vec3 viewPosition;
uniform vec4 colDiffuse;
uniform float time;
uniform float cells;     // cantidad de celdas de conveccion
uniform float activity;  // manchas y contraste: 0 lisa, 1 muy activa

out vec4 finalColor;

#include "star.glsl"

void main() {
    float mu = max(dot(normalize(normal), normalize(viewPosition - world)), 0.0);
    finalColor = vec4(starSurface(local, mu, colDiffuse.rgb, cells, activity, time), 1.0);
}

#version 330

in vec3 ray;
out vec4 finalColor;

#include "abyss.glsl"

void main() {
    finalColor = vec4(abyss(normalize(ray)), 1.0);
    gl_FragDepth = 1.0;
}

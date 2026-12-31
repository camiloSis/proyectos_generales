#version 330

in vec3 ray;
out vec4 finalColor;

#include "icesky.glsl"

void main() {
    finalColor = vec4(icySky(normalize(ray)), 1.0);
    gl_FragDepth = 1.0;
}

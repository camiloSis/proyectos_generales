#version 330

// Convierte un panorama equirectangular en una cara de cubemap.
uniform vec4 turn;  // cuaternion: orientacion del panorama

out vec4 finalColor;

#include "cubeface.glsl"

const float PI = 3.14159265;

vec3 panorama(vec3 d) {
    d += 2.0 * cross(turn.xyz, cross(turn.xyz, d) + turn.w * d);
    // El centro de la imagen queda al frente (-z).
    vec2 uv = vec2(0.5 + atan(d.x, -d.z) / (2.0 * PI), 0.5 - asin(clamp(d.y, -1.0, 1.0)) / PI);
    return textureLod(texture0, uv, 0.0).rgb;
}

void main() {
    if (level > 0) {
        finalColor = halvePrevious();
        return;
    }
    // Varias muestras por pixel: cerca de los polos la imagen esta muy estirada.
    vec3 sum = vec3(0.0);
    for (int i = 0; i < 16; i++) {
        vec2 offset = (vec2(i % 4, i / 4) + 0.5) / 4.0 - 0.5;
        sum += panorama(faceDirection(gl_FragCoord.xy + offset));
    }
    finalColor = vec4(sum / 16.0, 1.0);
}

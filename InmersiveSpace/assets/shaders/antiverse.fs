#version 330

// El universo del otro lado del anillo singular. Cada pixel mira en linea recta: si la mirada
// atraviesa el disco que encierra el anillo, ve el lado contrario al de la camara. Como la regla es la misma
// a los dos lados, al cruzarlo la imagen no salta. Representacion artistica.
uniform samplerCube skyHere;
uniform vec3 axis;       // del anillo
uniform float ring;      // su radio
uniform int beyond;      // 1: la camara ya esta en el antiverso
uniform float shown;

#include "lens.glsl"

void main() {
    vec3 direction = normalize(ray);
    vec3 eye = -toCenter;
    if (!seesAntiverse(eye, direction, axis, ring, beyond)) discard;

    // Alli la gravedad repele: la luz se aparta del centro.
    float along = dot(toCenter, direction);
    vec3 nearest = eye + direction * along;
    float ahead = 0.5 + 0.5 * along / sqrt(along * along + 1.5);
    vec3 seen = normalize(direction + nearest * (2.0 * ahead / (dot(nearest, nearest) + 1.5)));
    vec3 color = sampleSky(skyHere, seen, dFdx(seen), dFdy(seen));
    // Colores cambiados, para que no parezca otro rincon del mismo cielo.
    color = vec3(color.b * 0.75 + color.r * 0.55, color.r * 0.55, color.g * 0.9 + color.b * 0.35) * 2.3;
    finalColor = vec4(color, shown);
    gl_FragDepth = 1.0;
}

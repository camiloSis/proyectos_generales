#version 330 core
// Prueba numérica con el shader real (./visor_kerr --prueba). En vez de un color, cada píxel guarda
// los números de un rayo del plano ecuatorial: b, estado, error de H y pasos.

uniform float giro;
uniform float carga;
uniform float calidad;
uniform float pasos;
uniform float rayos;

out vec4 numeros;

#include "../shaders/escena.glsl"

void main() {
    // La misma cámara que pruebas/sombra.py: a 30 masas, mirando al centro desde -y.
    float angulo = mix(-0.35, 0.35, (gl_FragCoord.x - 0.5) / (rayos - 1.0));
    Agujero agujero = Agujero(giro, carga);
    Rayo salida = rayoDeCamara(agujero, vec3(0.0, -30.0, 0.0), vec3(sin(angulo), cos(angulo), 0.0));
    Resultado res;
    trazar(agujero, salida, calidad, int(topeDePasos(agujero, pasos, calidad)), res);
    float b = momentoAngular(salida) / -salida.pt;  // L_z / E
    numeros = vec4(b, float(res.estado), hamiltoniano(agujero, res.rayo), float(res.pasos));
}

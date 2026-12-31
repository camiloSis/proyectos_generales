#version 330 core
// Entrada para el programa. Se ejecuta una vez por píxel: arma el rayo que llega a ese píxel, lo sigue
// hacia atrás y le da color. La física está en kerr.glsl y disco.glsl.

uniform float giro;
uniform float carga;
uniform float disco_opacidad;
uniform float disco_exterior;
uniform float disco_interior_desnuda;
uniform float disco_temperatura;
uniform float calidad;
uniform float pasos;
uniform int modo;

uniform vec2 tamano;       // de la imagen completa, en píxeles
uniform vec2 origen;       // qué parte de ella se dibuja: un mosaico, o un punto dentro de cada píxel
uniform bool lineal;       // devolver luz y no el color de pantalla, para promediar muestras
uniform float tangente;    // de la mitad del campo de visión vertical
uniform vec3 camara, frente, derecha, arriba;

uniform sampler2D cieloCerca;  // nuestro lado del anillo
uniform sampler2D cieloLejos;  // el otro

out vec4 salidaColor;

#include "escena.glsl"

vec3 colorDelPixel() {
    vec2 p = (2.0 * (gl_FragCoord.xy + origen) - tamano) / tamano.y * tangente;
    Agujero agujero = Agujero(giro, carga);
    Rayo salida = rayoDeCamara(agujero, camara, normalize(frente + p.x * derecha + p.y * arriba));
    float lz = momentoAngular(salida);
    float pasosMaximos = topeDePasos(agujero, pasos, calidad);
    Resultado res;
    trazar(agujero, salida, calidad, int(pasosMaximos), res);

    if (modo == PASOS || modo == ERROR_H) return depurar(agujero, res, modo, pasosMaximos);
    vec3 cielo;
    vec2 uv = puntoDelPanorama(res.direccion);
    // Nivel 0 a mano: en la costura uv salta de 1 a 0, y la tarjeta elegiría el nivel más borroso.
    if (modo == CUADRICULA) cielo = cuadricula(res.direccion, res.rayo.lado);
    else if (res.rayo.lado > 0.0) cielo = textureLod(cieloCerca, uv, 0.0).rgb;
    else cielo = textureLod(cieloLejos, uv, 0.0).rgb;
    Disco disco = hacerDisco(agujero, disco_interior_desnuda, disco_exterior, disco_temperatura, disco_opacidad);
    return componer(agujero, disco, lz, res, cielo);
}

void main() {
    vec3 color = clamp(colorDelPixel(), 0.0, 1.0);
    if (lineal) color = pow(color, vec3(2.2));
    salidaColor = vec4(color, 1.0);
}

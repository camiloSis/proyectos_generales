// Entrada para la extensión Shader Toy de VS Code (stevensona.shader-toy).
// Abrir este archivo y ejecutar "Shader Toy: Show GLSL Preview".
// Arrastrar con el mouse para dar vueltas alrededor del agujero.

#iChannel0 "file://../assets/vialactea.jpg"
#iChannel0::WrapMode "Repeat"
#iChannel1 "file://../assets/andromeda.jpg"
#iChannel1::WrapMode "Repeat"

#iUniform float giro = 0.9 in { 0.0, 1.3 }
// Con carga, las órbitas del disco son una aproximación: se calculan como si Q fuera 0.
#iUniform float carga = 0.0 in { 0.0, 1.0 }
#iUniform float distancia = 30.0 in { 4.0, 100.0 }
#iUniform float calidad = 0.2 in { 0.05, 0.3 }
#iUniform float disco_opacidad = 0.85 in { 0.0, 1.0 }
#iUniform float disco_exterior = 14.0 in { 4.0, 30.0 }
// Solo se usa sin horizonte. Con horizonte, el borde interior es la última órbita estable.
#iUniform float disco_interior_desnuda = 2.0 in { 0.5, 10.0 }
#iUniform float disco_temperatura = 6000.0 in { 2000.0, 12000.0 }
// 0: normal. 1: número de pasos. 2: error de H. 3: cuadrícula en el cielo.
#iUniform float modo = 0.0 in { 0.0, 3.0 } step 1.0

#include "escena.glsl"  // que a su vez incluye disco.glsl y kerr.glsl

const float CAMPO_VERTICAL = 45.0;  // grados
const float PASOS_MAXIMOS = 700.0;

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    // iMouse vale 0 hasta el primer clic: se empieza 10 grados por encima del disco.
    vec2 raton = iMouse.x > 0.0 ? iMouse.xy / iResolution.xy - 0.5 : vec2(0.0, -10.0 / 180.0);
    float vuelta = -PI / 2.0 - 2.0 * PI * raton.x;
    float altura = clamp(-PI * raton.y, -1.5, 1.5);
    vec3 camara = distancia * vec3(cos(altura) * cos(vuelta), cos(altura) * sin(vuelta), sin(altura));

    vec3 frente = -normalize(camara);
    vec3 derecha = normalize(cross(frente, vec3(0.0, 0.0, 1.0)));
    vec3 arriba = cross(derecha, frente);
    vec2 p = (2.0 * fragCoord - iResolution.xy) / iResolution.y * tan(radians(0.5 * CAMPO_VERTICAL));

    Agujero agujero = Agujero(giro, carga);
    Rayo salida = rayoDeCamara(agujero, camara, normalize(frente + p.x * derecha + p.y * arriba));
    float lz = momentoAngular(salida);
    float pasosMaximos = topeDePasos(agujero, PASOS_MAXIMOS, calidad);
    Resultado res;
    trazar(agujero, salida, calidad, int(pasosMaximos), res);

    int que = int(modo + 0.5);
    if (que == PASOS || que == ERROR_H) {
        fragColor = vec4(depurar(agujero, res, que, pasosMaximos), 1.0);
        return;
    }
    vec3 cielo;
    vec2 uv = puntoDelPanorama(res.direccion);
    // Nivel 0 a mano: en la costura uv salta de 1 a 0, y la tarjeta elegiría el nivel más borroso.
    if (que == CUADRICULA) cielo = cuadricula(res.direccion, res.rayo.lado);
    else if (res.rayo.lado > 0.0) cielo = textureLod(iChannel0, uv, 0.0).rgb;
    else cielo = textureLod(iChannel1, uv, 0.0).rgb;
    Disco disco = hacerDisco(agujero, disco_interior_desnuda, disco_exterior, disco_temperatura, disco_opacidad);
    fragColor = vec4(componer(agujero, disco, lz, res, cielo), 1.0);
}

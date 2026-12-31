// Disco de acreción: gas delgado en el plano ecuatorial, en órbitas circulares.
// Trae consigo kerr.glsl: quien use este archivo no debe incluirlo otra vez. No declara uniforms ni
// entradas.

#include "kerr.glsl"

struct Disco {
    float interior;     // radios r, no distancias al eje
    float exterior;
    float temperatura;  // la máxima, en kelvin. Es ilustrativa: un disco real emite sobre todo en rayos X
    float opacidad;     // 0 a 1
};

// Última órbita circular estable: más adentro el gas cae. Vale con Q = 0 y giro de 0 a 1.
float radioISCO(float a) {
    float z1 = 1.0 + pow(1.0 - a * a, 1.0 / 3.0) * (pow(1.0 + a, 1.0 / 3.0) + pow(max(1.0 - a, 0.0), 1.0 / 3.0));
    float z2 = sqrt(3.0 * a * a + z1 * z1);
    return 3.0 + z2 - sqrt((3.0 - z1) * (3.0 + z1 + 2.0 * z2));
}

// g = frecuencia que llega / frecuencia emitida: menor que 1 enrojece, mayor azulea. Reúne el
// Doppler del giro del gas y la gravedad. Devuelve 0 donde no puede haber una órbita circular.
// pt y lz se conservan, pero lz hay que tomarlo donde el rayo sale de la cámara: junto al horizonte p
// crece tanto que perdería todas las cifras.
float corrimiento(Agujero agujero, float pt, float lz, vec3 x) {
    Campo c = campoKerr(agujero, x, 1.0);
    // Exacta para Q = 0; con carga es una aproximación.
    float omega = 1.0 / (pow(c.r, 1.5) + agujero.giro);
    // El gas se mueve según (1, v). Su longitud, con la métrica, da cuánto se atrasa su reloj.
    vec3 v = omega * vec3(-x.y, x.x, 0.0);
    float kv = 1.0 + dot(c.k, v);
    float norma = 1.0 - dot(v, v) - c.f * kv * kv;
    if (norma <= 0.0) return 0.0;
    // p·u de la cámara vale 1, por cómo se construye el rayo.
    return max(sqrt(norma) / (pt + omega * lz), 0.0);
}

// Luz de un cuerpo negro (ley de Planck) en rojo, verde y azul, respecto a uno blanco de 6500 K.
vec3 cuerpoNegro(float kelvin) {
    const vec3 ONDA = vec3(610.0, 550.0, 465.0);  // nanómetros
    vec3 e = 1.4388e7 / ONDA;                     // hc / k, en nm K
    return (exp(e / 6500.0) - 1.0) / (exp(min(e / max(kelvin, 300.0), 80.0)) - 1.0);
}

// Color (rgb) y opacidad (a) del disco en un punto del plano ecuatorial.
vec4 colorDisco(Agujero agujero, Disco disco, float pt, float lz, vec3 x) {
    float r = radioKerr(agujero, x);
    if (r < disco.interior || r > disco.exterior) return vec4(0.0);
    float g = corrimiento(agujero, pt, lz, x);
    if (g <= 0.0) return vec4(0.0);
    // Disco delgado: nulo en el borde interior, máximo en 49/36 de este y luego cae como r^(-3/4).
    float u = disco.interior / r;
    float perfil = pow(max(u * u * u * (1.0 - sqrt(u)), 0.0), 0.25) / 0.488;
    // Anillos tenues, para distinguir qué parte del disco se ve en cada imagen.
    float anillos = 0.75 + 0.15 * sin(27.0 * log(r)) + 0.10 * sin(71.0 * log(r));
    float orilla = smoothstep(disco.exterior, 0.85 * disco.exterior, r);
    // Un cuerpo negro corrido por g se ve igual que otro a g veces su temperatura. El g^4 del
    // brillo ya va incluido.
    return vec4(cuerpoNegro(g * disco.temperatura * perfil), disco.opacidad * orilla * anillos);
}

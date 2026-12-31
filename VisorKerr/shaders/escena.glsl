// Cómo se convierte un rayo ya trazado en un color. Lo comparten el prototipo y el programa, para que
// den la misma imagen. Trae consigo disco.glsl y kerr.glsl. No declara uniforms ni lee texturas.

#include "disco.glsl"

const float PI = 3.14159265;

// Qué se dibuja.
const int NORMAL = 0;
const int PASOS = 1;
const int ERROR_H = 2;
const int CUADRICULA = 3;

float longitudDe(vec3 d) { return atan(d.y, d.x); }
float latitudDe(vec3 d) { return asin(clamp(d.z, -1.0, 1.0)); }

// Dónde leer un panorama equirrectangular visto desde dentro, con +z arriba.
vec2 puntoDelPanorama(vec3 d) {
    // La longitud crece hacia la izquierda de quien mira, y en la imagen hacia la derecha.
    return vec2(0.5 - longitudDe(d) / (2.0 * PI), 0.5 + latitudDe(d) / PI);
}

// Líneas cada 15 grados; un color por cuadrante, y más claro el hemisferio norte. El otro lado del
// anillo, en negativo.
vec3 cuadricula(vec3 d, float lado) {
    float longitud = longitudDe(d), latitud = latitudDe(d);
    vec2 q = degrees(vec2(longitud, latitud)) / 15.0;
    vec2 lejos = abs(fract(q + 0.5) - 0.5) * vec2(max(cos(latitud), 0.05), 1.0);
    vec3 color = 0.5 + 0.5 * cos(longitud + vec3(0.0, 2.1, 4.2));
    color *= latitud > 0.0 ? 0.55 : 0.25;
    color = mix(vec3(1.0), color, smoothstep(0.03, 0.06, min(lejos.x, lejos.y)));
    return lado > 0.0 ? color : 1.0 - color;
}

// De azul (0) a rojo (1).
vec3 escalaDeColor(float t) {
    return clamp(vec3(3.0 * t - 1.0, 1.5 - abs(3.0 * t - 1.5), 1.0 - 2.0 * t), 0.0, 1.0);
}

// Magenta: se acabaron los pasos. Blanco: chocó con el anillo.
vec3 depurar(Agujero agujero, Resultado res, int modo, float pasosMaximos) {
    if (res.estado == SIN_PASOS) return vec3(1.0, 0.0, 1.0);
    if (res.estado == ANILLO) return vec3(1.0);
    if (modo == PASOS) return escalaDeColor(float(res.pasos) / pasosMaximos * 2.0);  // rojo desde la mitad
    // Azul: 1e-7 o menos. Rojo: 1e-3 o más, el máximo que se admite. No tiene sentido en los
    // capturados: junto al horizonte p crece sin límite.
    if (res.estado == CAPTURADO) return vec3(0.0);
    return escalaDeColor((log(max(abs(hamiltoniano(agujero, res.rayo)), 1e-9)) / log(10.0) + 7.0) / 4.0);
}

// Tope de pasos según la calidad: con pasos más cortos, o sin horizonte, hacen falta más.
float topeDePasos(Agujero agujero, float pasos, float h0) {
    return pasos * max(1.0, 0.2 / h0) * (radioHorizonte(agujero) > 0.0 ? 1.0 : 3.0);
}

// El borde interior es la última órbita estable; sin horizonte no se calcula y se usa el manual.
Disco hacerDisco(Agujero agujero, float interiorDesnuda, float exterior, float temperatura, float opacidad) {
    float interior = radioHorizonte(agujero) > 0.0 ? radioISCO(agujero.giro) : interiorDesnuda;
    return Disco(interior, exterior, temperatura, opacidad);
}

// El disco es semitransparente: se suman sus imágenes de la más cercana a la más lejana, y cada una
// deja pasar solo parte de la luz de las siguientes. lz: el del rayo al salir de la cámara. cielo: lo que hay detrás, tal como viene en la foto.
vec3 componer(Agujero agujero, Disco disco, float lz, Resultado res, vec3 cielo) {
    vec3 luz = vec3(0.0);
    float pasa = 1.0;
    for (int j = 0; j < CRUCES; j++) {
        if (j >= res.cruces) break;
        vec4 gas = colorDisco(agujero, disco, res.rayo.pt, lz, vec3(res.cruce[j], 0.0));
        luz += pasa * gas.a * gas.rgb;
        pasa *= 1.0 - gas.a;
    }
    // El disco puede brillar más que la pantalla: se comprime. La foto ya viene lista, y solo se pasa
    // a luz lineal para poder sumarla.
    vec3 color = 1.0 - exp(-1.3 * luz);
    if (res.estado == ESCAPA) color += pasa * pow(cielo, vec3(2.2));
    return pow(color, vec3(1.0 / 2.2));
}

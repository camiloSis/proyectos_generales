#version 330

// Agujero negro de Schwarzschild visto por un observador en caída libre
// (Painlevé-Gullstrand) o quieto. Unidades: c = 1, r_s = 1.

out vec4 finalColor;

uniform vec2 tamano;
uniform vec2 medioCampo;  // tangentes de la mitad del campo de visión
uniform vec3 camPos;
uniform vec3 camDerecha;
uniform vec3 camArriba;
uniform vec3 camFrente;
uniform int estatico;
uniform int salida;       // 0 imagen; para validar: 1 dirección final, 2 radio y g de dos cruces del disco
uniform int disco;
// 1: la luz sigue las geodésicas. 0: va recta y el agujero es una bola negra de radio 1; quedan
// la aberración y el Doppler. Lo intermedio solo suaviza el cambio, y dentro del horizonte es 1.
uniform float lente = 1.0;
uniform float tiempo;     // en r_s/c
uniform samplerCube cielo;
uniform int pasosMaximos;
uniform float giroMaximo;

const float PI = 3.14159265;
const float DISCO_DENTRO = 3.0;  // última órbita circular estable
const float DISCO_FUERA = 12.0;
// Imagen directa y secundarias. Cada una es unas 23 veces más fina que la anterior:
// la quinta ya no llega a un píxel.
const int CRUCES = 4;
const float IMPACTO_CRITICO = 2.5980762;  // 3*sqrt(3)/2
const float TOPE = 12.0;  // al promediar, que un solo rayo muy brillante no domine
const float CARA = 1024.0;  // píxeles de cada cara del cubemap
const mat3 XYZ_A_RGB = mat3(3.2406, -0.9689, 0.0557, -1.5372, 1.8758, -0.2040, -0.4986, 0.0415, 1.0570);
const float TEMPERATURA = 4600.0;  // máxima del disco, ilustrativa

// --- Cielo -----------------------------------------------------------------

vec3 azar(vec3 p) {
    p = fract(p * vec3(0.1031, 0.1030, 0.0973));
    p += dot(p, p.yxz + 33.33);
    return fract((p.xxy + p.yxx) * p.zyx);
}

float ruido(vec3 p) {
    vec3 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    vec2 e = vec2(0.0, 1.0);
    return mix(mix(mix(azar(i + e.xxx).x, azar(i + e.yxx).x, f.x), mix(azar(i + e.xyx).x, azar(i + e.yyx).x, f.x), f.y),
               mix(mix(azar(i + e.xxy).x, azar(i + e.yxy).x, f.x), mix(azar(i + e.xyy).x, azar(i + e.yyy).x, f.x), f.y),
               f.z);
}

// Color de un cuerpo negro, con luminancia 1 (ajuste de Kim et al. al lugar de Planck).
vec3 cuerpoNegro(float kelvin) {
    float t = 1000.0 / clamp(kelvin, 1667.0, 25000.0);
    float x = kelvin < 4000.0 ? ((-0.2661239 * t - 0.2343589) * t + 0.8776956) * t + 0.179910
                              : ((-3.0258469 * t + 2.1070379) * t + 0.2226347) * t + 0.240390;
    float y = kelvin < 2222.0   ? ((-1.1063814 * x - 1.34811020) * x + 2.18555832) * x - 0.20219683
              : kelvin < 4000.0 ? ((-0.9549476 * x - 1.37418593) * x + 2.09137015) * x - 0.16748867
                                : ((3.0817580 * x - 5.87338670) * x + 3.75112997) * x - 0.37001483;
    vec3 xyz = vec3(x / y, 1.0, (1.0 - x - y) / y);
    return max(XYZ_A_RGB * xyz, 0.0);
}

// Color de una línea de emisión (ajuste de Wyman et al. a las curvas del ojo).
vec3 lineaEspectral(float nm) {
    vec2 x = (vec2(nm) - vec2(595.8, 446.8)) / vec2(33.33, 19.44);
    vec2 yz = (vec2(log(nm)) - log(vec2(556.3, 449.8))) / vec2(0.075, 0.051);
    vec3 xyz = vec3(dot(vec2(1.065, 0.366), exp(-0.5 * x * x)), vec2(1.014, 1.839) * exp(-0.5 * yz * yz));
    // Un color espectral puro no cabe en la pantalla y las nebulosas también tienen
    // luz blanca de estrellas: se suaviza a gusto.
    return mix(vec3(xyz.y * 0.6 + 0.08), max(XYZ_A_RGB * xyz, 0.0), 0.45);
}

// huella: ángulo de cielo que cubre el píxel. Donde la lente comprime el cielo se lee
// un nivel más pequeño del cubemap, que ya está promediado: así no parpadea.
vec3 muestraCielo(vec3 d, float huella, float g) {
    vec4 q = textureLod(cielo, d, max(log2(huella * CARA / (0.5 * PI)), 0.0));
    float kelvin = q.g / max(q.r, 1e-6) * 10000.0;
    vec3 color = cuerpoNegro(g * kelvin) * q.r + lineaEspectral(656.3 / g) * q.b + lineaEspectral(500.7 / g) * q.a;
    return color * pow(g, 4.0);
}

// --- Disco -----------------------------------------------------------------

// ancho: cuánto radio cubre un píxel. Lo más fino que eso se promedia.
float vetas(float r, float angulo, float giro, float ancho) {
    float a = angulo - giro * sqrt(0.5 / (r * r * r));
    vec2 p = vec2(cos(a), sin(a));
    float grueso = mix(ruido(vec3(p * 2.5, r * 2.2)), 0.5, smoothstep(0.12, 0.5, ancho * 2.2));
    float fino = mix(ruido(vec3(p * 7.0, r * 8.0 + 40.0)), 0.5, smoothstep(0.12, 0.5, ancho * 8.0));
    return grueso * 0.6 + fino * 0.4;
}

// Color observado (rgb) y opacidad (a).
vec4 gasDisco(vec3 punto, float g, float ancho) {
    float r = length(punto);
    // Con giro positivo alrededor de +y, el ángulo crece de z hacia x.
    float angulo = atan(punto.x, punto.z);
    // El giro diferencial enrollaría la textura sin fin: se alternan dos copias que
    // se reinician cuando no se ven.
    const float CICLO = 60.0;
    float a = fract(tiempo / CICLO), b = fract(a + 0.5);
    float gas = mix(vetas(r, angulo, (a - 0.5) * CICLO, ancho), vetas(r, angulo, (b - 0.5) * CICLO + 200.0, ancho),
                    abs(2.0 * a - 1.0));
    gas = smoothstep(0.2, 0.8, gas);

    // Perfil de disco fino: nulo en el borde interior y máximo en r = 49/36 de este.
    float perfil = pow(max(1.0 - sqrt(DISCO_DENTRO / r), 0.0) / (r * r * r), 0.25) / 0.2142;
    float emitida = TEMPERATURA * perfil;
    float orilla = smoothstep(DISCO_FUERA, DISCO_FUERA * 0.8, r) * smoothstep(DISCO_DENTRO, DISCO_DENTRO * 1.03, r);
    vec3 luz = cuerpoNegro(g * emitida) * pow(g * perfil, 4.0) * (0.25 + 1.5 * gas);
    return vec4(luz, orilla * mix(0.55, 0.97, gas));
}

// --- Rayos -----------------------------------------------------------------

float curvatura(float u) { return u * (1.5 * lente * u - 1.0); }  // d2u/dphi2

// Frecuencia observada / emitida por el gas en órbita circular a distancia rd.
// energia y momentoY: del fotón, cuando la cámara lo mide con frecuencia 1.
float corrimientoDisco(float rd, float energia, float momentoY) {
    float omega = sqrt(0.5 / (rd * rd * rd));
    float ut = 1.0 / sqrt(1.0 - 1.5 / rd);
    return 1.0 / (ut * (energia - omega * momentoY));
}

// Polinomio de Hermite entre los dos extremos del paso.
float interpolar(float u0, float v0, float u1, float v1, float h, float t) {
    float t2 = t * t, t3 = t2 * t;
    return (2.0 * t3 - 3.0 * t2 + 1.0) * u0 + (t3 - 2.0 * t2 + t) * h * v0 + (3.0 * t2 - 2.0 * t3) * u1 + (t3 - t2) * h * v1;
}

struct Rayo {
    bool escapa;
    vec3 final;               // dirección en el infinito
    float E;                  // energía: 1/E es el corrimiento del cielo
    float impacto;            // parámetro de impacto; el crítico separa cielo y sombra
    int cruces;
    vec4 datosCruce[CRUCES];  // punto del disco y su g
};

Rayo trazar(vec3 n) {
    Rayo rayo;
    rayo.escapa = false;
    rayo.final = n;
    rayo.cruces = 0;
    for (int i = 0; i < CRUCES; i++) rayo.datosCruce[i] = vec4(0.0);

    float r = length(camPos);
    vec3 rHat = camPos / r;
    float c = clamp(dot(n, rHat), -1.0, 1.0);
    vec3 lado = n - c * rHat;
    float s = length(lado);
    bool quieto = estatico == 1 && r > 1.0;
    float beta = quieto ? 0.0 : sqrt(1.0 / r);
    float E = quieto ? 1.0 : 1.0 + beta * c;
    // Quieto, E = 1 deja el cielo sin corrimiento; el disco sí necesita la energía real.
    float energiaDisco = quieto ? sqrt(1.0 - 1.0 / r) : E;
    float momentoY = -cross(camPos, n).y;
    rayo.E = E;
    rayo.impacto = r * s / max(energiaDisco, 1e-4);

    // Con E <= 0 ninguna luz del exterior puede llegar desde esa dirección.
    if (E <= 0.0) return rayo;
    if (s < 1e-4) {
        // Rayo radial: recto hacia afuera o recto al agujero.
        rayo.escapa = quieto ? c > 0.0 : c + beta > 0.0;
        return rayo;
    }

    lado /= s;
    float u = 1.0 / r;
    // Es la dirección que mediría alguien quieto ahí; con lente, además, el espacio curvado.
    float v = quieto ? -c * sqrt(1.0 - lente / r) / (r * s) : -(c + beta) / (r * s * sqrt(1.0 - (1.0 - lente) / r));
    float phi = 0.0;
    float conservada = pow(E / (r * s), 2.0);
    float cruce = atan(-rHat.y, lado.y);
    if (cruce <= 1e-6) cruce += PI;
    // Dentro del plano del disco, mirando a lo largo de él, no hay cruces.
    if (abs(rHat.y) + abs(lado.y) < 1e-6) cruce = 1e9;

    for (int i = 0; i < pasosMaximos; i++) {
        // Más fino cerca de la esfera de fotones (u = 2/3) y donde u cambia rápido.
        float h = giroMaximo * mix(0.35, 1.0, smoothstep(0.0, 0.3, abs(u - 2.0 / 3.0)));
        h = min(h, giroMaximo * 1.2 * (u + 0.15) / max(abs(v), 1e-6));

        // Runge-Kutta de cuarto orden.
        float a1 = curvatura(u);
        float v2 = v + 0.5 * h * a1, a2 = curvatura(u + 0.5 * h * v);
        float v3 = v + 0.5 * h * a2, a3 = curvatura(u + 0.5 * h * v2);
        float v4 = v + h * a3, a4 = curvatura(u + h * v3);
        float un = u + h / 6.0 * (v + 2.0 * v2 + 2.0 * v3 + v4);
        float vn = v + h / 6.0 * (a1 + 2.0 * a2 + 2.0 * a3 + a4);

        if (un <= 0.0) {
            // El disco no llega tan lejos: aquí ya no puede haber cruces.
            phi += h * u / (u - un);  // u casi no se curva cerca de 0
            rayo.escapa = true;
            break;
        }
        // Dentro del horizonte v^2 y u^3 son enormes y casi iguales: con 32 bits se pierde
        // la diferencia. Se recupera con la cantidad conservada v^2 + u^2 - u^3 = E^2/(r s)^2.
        if (un > 1.0 && vn < 0.0) vn = -sqrt(conservada + un * un * (un - 1.0));

        // Cruce del plano del disco: ocurre cada media vuelta, a un phi conocido.
        if (phi + h >= cruce) {
            float uc = interpolar(u, v, un, vn, h, (cruce - phi) / h);
            if (uc > 1.0 / DISCO_FUERA && uc < 1.0 / DISCO_DENTRO) {
                vec3 punto = (cos(cruce) * rHat + sin(cruce) * lado) / uc;
                float gd = corrimientoDisco(1.0 / uc, energiaDisco, momentoY);
                if (rayo.cruces < CRUCES) rayo.datosCruce[rayo.cruces] = vec4(punto, gd);
                rayo.cruces++;
            }
            cruce += PI;
        }
        u = un;
        v = vn;
        phi += h;
        if (u > 1.0 && v > 0.0) break;
    }
    rayo.final = cos(phi) * rHat + sin(phi) * lado;
    return rayo;
}

// anchos y huella: cuánto disco y cuánto cielo cubre el píxel.
vec3 sombrear(Rayo rayo, vec4 anchos, float huella, out float libre) {
    vec3 color = vec3(0.0);
    libre = 1.0;  // fracción de luz que aún deja pasar el disco
    // Las imágenes del disco, de la más cercana a la más lejana.
    for (int i = 0; i < min(rayo.cruces, CRUCES); i++) {
        if (disco == 0) break;
        vec4 gas = gasDisco(rayo.datosCruce[i].xyz, rayo.datosCruce[i].w, anchos[i]);
        color += libre * gas.rgb * gas.a;
        libre *= 1.0 - gas.a;
    }
    // Al borde de la zona negra E tiende a 0 y g a infinito: se limita solo para dibujar.
    float g = min(1.0 / max(rayo.E, 1e-4), 8.0);
    if (rayo.escapa) color += libre * muestraCielo(rayo.final, huella, g);
    return color;
}

vec3 mirada(vec2 pixel) {
    vec2 ndc = pixel / tamano * 2.0 - 1.0;
    return normalize(camFrente + ndc.x * medioCampo.x * camDerecha + ndc.y * medioCampo.y * camArriba);
}

void main() {
    Rayo rayo = trazar(mirada(gl_FragCoord.xy));
    if (salida == 1) {
        finalColor = vec4(rayo.final, rayo.escapa ? 1.0 : 0.0);
        return;
    }
    if (salida == 2) {
        vec4 a = rayo.datosCruce[0], b = rayo.datosCruce[1];
        finalColor = vec4(length(a.xyz), a.w, length(b.xyz), b.w);
        return;
    }

    // Las derivadas entre píxeles vecinos solo valen aquí, fuera de los bucles.
    float huella = clamp(max(length(dFdx(rayo.final)), length(dFdy(rayo.final))), 1e-5, 0.03);
    vec4 anchos = fwidth(vec4(length(rayo.datosCruce[0].xyz), length(rayo.datosCruce[1].xyz),
                              length(rayo.datosCruce[2].xyz), length(rayo.datosCruce[3].xyz)));
    float cambio = fwidth(min(rayo.impacto, 20.0));
    float libre, otro;
    vec3 color = sombrear(rayo, anchos, huella, libre);
    // El anillo de fotones es más fino que un píxel y saldría punteado: junto al borde
    // de la sombra se promedian cuatro rayos más.
    // El borde de la bola, sin lente, tiene otro parámetro: solo se afina el de la sombra.
    if (abs(rayo.impacto - IMPACTO_CRITICO) < 2.5 * cambio) {
        color = min(color, vec3(TOPE)) * 0.2;
        for (int i = 0; i < 4; i++) {
            vec2 lugar = vec2(i < 2 ? 0.125 : 0.375, (i & 1) == 0 ? 0.375 : -0.125) * (i == 1 || i == 2 ? -1.0 : 1.0);
            color += min(sombrear(trazar(mirada(gl_FragCoord.xy + lugar)), anchos, huella, otro), vec3(TOPE)) * 0.2;
        }
    }
    // Brillo lineal, sin límite: el resplandor y el tone mapping van después.
    finalColor = vec4(min(color, 6.0e4), 1.0);
}

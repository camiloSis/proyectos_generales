#version 330

// Genera una cara del cubemap del cielo. No guarda colores sino datos, para poder
// aplicar después el corrimiento de cada rayo:
//   r: brillo de cuerpo negro   g: ese brillo por su temperatura / 10000 K
//   b: nebulosas en la línea H-alfa (656 nm)   a: nebulosas en la línea O III (501 nm)

out vec4 finalColor;

uniform int cara;
uniform int nivel;            // 0 dibuja; los demás reducen a la mitad el nivel anterior
uniform float lado;           // píxeles de la cara
uniform sampler2D anterior;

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

float nubes(vec3 p) {
    float suma = 0.0, peso = 0.5;
    for (int i = 0; i < 7; i++) {
        suma += peso * ruido(p);
        p = p * 2.03 + 17.1;
        peso *= 0.5;
    }
    return suma;
}

// Brillo y temperatura de una capa de estrellas repartidas en celdas.
vec2 estrellas(vec3 d, float celdas, float fraccion, float brillo) {
    vec3 a = abs(d);
    vec3 eje = a.x > a.y && a.x > a.z ? d.yzx : a.y > a.z ? d.zxy : d.xyz;
    float indice = a.x > a.y && a.x > a.z ? 1.0 : a.y > a.z ? 2.0 : 3.0;
    vec2 p = (eje.xy / abs(eje.z) * 0.5 + 0.5) * celdas;
    vec3 celda = vec3(floor(p), sign(eje.z) * indice);
    vec3 h = azar(celda + celdas);
    vec3 k = azar(celda.yxz + 71.0 + celdas);
    if (k.x > fraccion) return vec2(0.0);
    float dist = length(fract(p) - (0.25 + 0.5 * h.xy)) / (0.0008 * celdas);
    float luz = exp(-dist * dist * 2.0) * brillo * (0.05 + 6.0 * pow(h.z, 9.0));
    return vec2(luz, mix(3200.0, 13000.0, k.y));
}

void main() {
    if (nivel > 0) {
        ivec2 p = ivec2(gl_FragCoord.xy) * 2;
        finalColor = 0.25 * (texelFetch(anterior, p, 0) + texelFetch(anterior, p + ivec2(1, 0), 0) +
                             texelFetch(anterior, p + ivec2(0, 1), 0) + texelFetch(anterior, p + ivec2(1, 1), 0));
        return;
    }
    vec2 q = gl_FragCoord.xy / lado * 2.0 - 1.0;
    vec3 d = cara == 0   ? vec3(1.0, -q.y, -q.x)
             : cara == 1 ? vec3(-1.0, -q.y, q.x)
             : cara == 2 ? vec3(q.x, 1.0, q.y)
             : cara == 3 ? vec3(q.x, -1.0, -q.y)
             : cara == 4 ? vec3(q.x, -q.y, 1.0)
                         : vec3(-q.x, -q.y, -1.0);
    d = normalize(d);

    vec4 cielo = vec4(0.0);
    for (int i = 0; i < 3; i++) {
        vec2 e = i == 0   ? estrellas(d, 45.0, 0.25, 5.0)
                 : i == 1 ? estrellas(d.zxy, 110.0, 0.25, 2.0)
                          : estrellas(d.yzx, 16.0, 0.12, 14.0);
        cielo.rg += e.x * vec2(1.0, e.y / 10000.0);
    }

    // Vía Láctea: banda de estrellas sin resolver con vetas de polvo.
    float altura = dot(d, normalize(vec3(0.35, 0.8, -0.5)));
    float grumos = nubes(d * 4.0);
    float polvo = smoothstep(0.42, 0.66, nubes(d * 6.0 + 9.0)) * exp(-altura * altura * 90.0);
    float banda = exp(-altura * altura * 18.0) * smoothstep(0.25, 0.8, grumos) * (1.0 - 0.85 * polvo);
    cielo.rg += 0.11 * banda * vec2(1.0, 0.56);

    // Nebulosas: ruido deformado por más ruido, solo en algunas regiones.
    vec3 giro = vec3(nubes(d * 2.0), nubes(d * 2.0 + 31.0), nubes(d * 2.0 + 67.0));
    float gas = nubes(d * 3.2 + giro * 2.4);
    float region = smoothstep(0.50, 0.70, nubes(d * 1.3 + 5.0) + 0.10 * exp(-altura * altura * 6.0));
    float densa = region * pow(smoothstep(0.38, 0.78, gas), 1.6);
    cielo.b = 0.42 * densa;
    cielo.a = 0.12 * densa * smoothstep(0.45, 0.75, nubes(d * 5.0 + giro * 3.0 + 80.0));
    finalColor = cielo;
}

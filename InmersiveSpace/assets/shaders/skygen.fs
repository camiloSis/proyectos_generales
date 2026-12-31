#version 330

// Genera una cara del cielo.
uniform int seed;
uniform vec3 cold;           // nubes
uniform vec3 warm;
uniform vec3 band;           // franja de la galaxia

out vec4 finalColor;

#include "cubeface.glsl"

// El mismo ruido que src/world/Noise.cpp: las nubes no cambian de sitio.
float hashCell(ivec3 c, int s) {
    uint h = uint(s) ^ (uint(c.x) * 0x8da6b343u) ^ (uint(c.y) * 0xd8163841u) ^ (uint(c.z) * 0xcb1ab31fu);
    h = (h ^ (h >> 15)) * 0x2c1b3c6du;
    h = (h ^ (h >> 12)) * 0x297a2d39u;
    h ^= h >> 15;
    return float(h >> 8) / 16777215.0;
}

float valueNoise(vec3 p, int s) {
    vec3 cell = floor(p), t = p - cell;
    t = t * t * (3.0 - 2.0 * t);
    ivec3 c = ivec3(cell);
    ivec2 e = ivec2(0, 1);
    return mix(mix(mix(hashCell(c, s), hashCell(c + e.yxx, s), t.x), mix(hashCell(c + e.xyx, s), hashCell(c + e.yyx, s), t.x), t.y),
               mix(mix(hashCell(c + e.xxy, s), hashCell(c + e.yxy, s), t.x), mix(hashCell(c + e.xyy, s), hashCell(c + e.yyy, s), t.x), t.y), t.z);
}

float fractal(vec3 p, int octaves, int s) {
    float sum = 0.0, weight = 1.0, total = 0.0;
    for (int i = 0; i < octaves; i++) {
        sum += valueNoise(p, s + i) * weight;
        total += weight;
        weight *= 0.5;
        p *= 2.03;
    }
    return sum / total;
}

// De una enana roja a una gigante azul.
vec3 starColor(float t) {
    return t < 0.5 ? mix(vec3(1.0, 0.52, 0.26), vec3(1.0, 0.93, 0.82), t * 2.0)
                   : mix(vec3(1.0, 0.93, 0.82), vec3(0.58, 0.73, 1.0), t * 2.0 - 1.0);
}

// Una capa de estrellas en celdas sobre un cubo propio. Ninguna toca el borde de su
// celda: por eso no se cortan al pasar de una cara a otra.
vec3 stars(vec3 d, float cells, float share, float light, int s) {
    vec3 a = abs(d);
    bool x = a.x > a.y && a.x > a.z, y = !x && a.y > a.z;
    vec3 q = x ? d.yzx : y ? d.zxy : d.xyz;
    vec2 p = (q.xy / abs(q.z) * 0.5 + 0.5) * cells;
    ivec3 c = ivec3(ivec2(floor(p)), (x ? 0 : y ? 1 : 2) * 2 + (q.z > 0.0 ? 1 : 0));
    if (hashCell(c, s) > share) return vec3(0.0);
    vec2 place = 0.25 + 0.5 * vec2(hashCell(c, s + 1), hashCell(c, s + 2));
    // En angulo, para que sean redondas tambien en las esquinas del cubo.
    vec3 there = normalize(vec3((floor(p) + place) / cells * 2.0 - 1.0, sign(q.z)));
    float away = length(normalize(q) - there);
    float power = 0.06 + 3.4 * pow(hashCell(c, s + 3), 9.0);  // pocas muy brillantes
    float width = 0.0011 * (1.0 + 0.12 * power);
    return starColor(hashCell(c, s + 4)) * light * power * exp(-away * away / (width * width));
}

void main() {
    if (level > 0) {
        finalColor = halvePrevious();
        return;
    }
    vec3 d = faceDirection(gl_FragCoord.xy);

    float warp = fractal(d * 2.0, 3, seed + 100);
    vec3 p = d * 2.6 + vec3(warp, -warp, warp) * 1.4;
    float clouds = smoothstep(0.45, 0.85, fractal(p, 7, seed));
    float hue = smoothstep(0.35, 0.65, fractal(d * 1.5, 2, seed + 200));

    // Franja de la galaxia: estrellas sin resolver, cortadas por vetas de polvo.
    float height = dot(d, normalize(vec3(0.35, 0.9, 0.25)));
    float glow = exp(-height * height * 14.0);
    float lumps = smoothstep(0.25, 0.8, fractal(p * 1.7, 6, seed + 300));
    float dust = smoothstep(0.46, 0.68, fractal(d * 5.0 + warp * 2.0, 6, seed + 400)) * exp(-height * height * 70.0);
    float core = exp(-height * height * 60.0) * (0.5 + lumps);

    vec3 color = vec3(4.0, 4.0, 11.0) / 255.0 + mix(cold, warm, hue) * clouds;
    color += band * (glow * lumps + 0.9 * core);
    color *= 1.0 - 0.75 * dust;

    float crowd = 0.6 + 1.6 * glow;
    vec3 light = stars(d, 110.0, 0.20 * crowd, 0.9, seed + 500) + stars(d.zxy, 60.0, 0.16 * crowd, 1.3, seed + 510)
               + stars(d.yzx, 18.0, 0.10, 2.6, seed + 520);
    finalColor = vec4(color + light * (1.0 - 0.6 * dust), 1.0);
}

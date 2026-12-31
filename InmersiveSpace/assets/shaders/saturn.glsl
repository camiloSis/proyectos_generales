// Saturno y sus anillos, en radios ecuatoriales y con el planeta en el origen.
// Proporciones y opacidades: NASA Saturn Fact Sheet y Saturnian Rings Fact Sheet.
#include "noise.glsl"

uniform vec3 axis;     // de giro; los anillos son perpendiculares a el
uniform vec3 sun;      // direccion hacia el Sol
uniform float turn;    // giro del planeta, radianes

const float FLATTEN = 60268.0 / 54364.0;  // ecuador entre polo
const float RINGS_IN = 1.110;
const float RINGS_OUT = 2.330;

// 1 entre a y b, con bordes suavizados al ancho de un pixel.
float strip(float x, float a, float b, float w) {
    return clamp((x - a) / w + 0.5, 0.0, 1.0) * clamp((b - x) / w + 0.5, 0.0, 1.0);
}

// Ruido a lo largo del radio; se apaga cuando es mas fino que un pixel.
float grooves(float x, float frequency, float w) {
    return mix(noise(vec3(x * frequency, 3.7, 8.1)), 0.5, smoothstep(0.3, 1.0, w * frequency));
}

// Profundidad optica a la distancia x; w: cuanto radio cubre un pixel.
float ringDepth(float x, float w) {
    w = max(w, 0.0008);
    float wide = grooves(x, 22.0, w), fine = grooves(x, 95.0, w), thin = grooves(x, 380.0, w);
    float detail = 0.45 * wide + 0.33 * fine + 0.22 * thin;
    float depth = strip(x, RINGS_IN, 1.236, w) * 0.012;                                   // D
    depth += strip(x, 1.239, 1.526, w) * mix(0.03, 0.40, smoothstep(0.25, 0.8, detail));  // C
    depth += strip(x, 1.526, 1.950, w) * mix(0.45, 2.60, smoothstep(0.2, 0.7, detail + 0.25 * (x - 1.70)));  // B
    depth += strip(x, 1.950, 2.030, w) * 0.10 * detail * 1.6;                             // division de Cassini
    float a = strip(x, 2.030, 2.270, w) * mix(0.45, 0.95, detail);                        // A
    a *= 1.0 - strip(x, 2.214, 2.2194, w);                                                // Encke
    a *= 1.0 - strip(x, 2.265, 2.2657, w);                                                // Keeler
    return depth + a + strip(x, 2.318, 2.324, w) * 0.10;                                  // F
}

vec3 ringColor(float x) {
    vec3 color = mix(vec3(0.50, 0.46, 0.41), vec3(0.94, 0.83, 0.68), smoothstep(1.46, 1.62, x));
    return mix(color, vec3(0.80, 0.74, 0.66), smoothstep(1.92, 2.05, x));
}

// Como una esfera en un espacio estirado a lo largo del eje.
vec3 rounded(vec3 v) { return v + axis * dot(v, axis) * (FLATTEN - 1.0); }

// Luz del Sol que llega a un punto de los anillos: el planeta les hace sombra.
float sunOnRings(vec3 p) {
    vec3 o = rounded(p), d = rounded(sun);
    float t = -dot(o, d) / dot(d, d);
    return t < 0.0 ? 1.0 : smoothstep(0.985, 1.01, length(o + d * t));
}

// Y la que llega al planeta a traves de los anillos.
float sunOnPlanet(vec3 p) {
    float rise = dot(sun, axis);
    float t = -dot(p, axis) / rise;
    if (abs(rise) < 1e-3 || t <= 0.0) return 1.0;
    float x = length(p + sun * t);
    if (x < RINGS_IN || x > RINGS_OUT) return 1.0;
    return exp(-ringDepth(x, 0.004) / abs(rise));
}

vec3 planetSurface(vec3 p, vec3 look, float w) {
    vec3 ball = rounded(p);           // en la esfera unidad
    vec3 up = normalize(rounded(ball));  // normal del elipsoide
    float height = dot(ball, axis);   // seno de la latitud
    vec3 east = normalize(cross(axis, abs(axis.y) < 0.99 ? vec3(0, 1, 0) : vec3(1, 0, 0)));
    float longitude = atan(dot(ball, cross(axis, east)), dot(ball, east)) + turn;
    float level = sqrt(max(1.0 - height * height, 0.0));
    vec3 q = vec3(cos(longitude) * level, sin(longitude) * level, height);

    // Los remolinos deforman un poco el borde de las bandas.
    float calm = 1.0 - smoothstep(0.02, 0.10, w);
    float swirl = (noise(q * vec3(5.0, 5.0, 26.0)) - 0.5) + 0.5 * calm * (noise(q * vec3(13.0, 13.0, 70.0) + 5.0) - 0.5);
    float lat = height + swirl * 0.022;
    float broad = noise(vec3(lat * 7.0, 1.3, 4.2));
    float medium = noise(vec3(lat * 19.0, 6.1, 2.8));
    float narrow = mix(0.5, noise(vec3(lat * 58.0, 9.4, 7.7)), 1.0 - smoothstep(0.006, 0.025, w));
    float tone = broad * 0.5 + medium * 0.32 + narrow * 0.18;
    vec3 color = mix(vec3(0.70, 0.54, 0.35), vec3(0.98, 0.88, 0.67), smoothstep(0.25, 0.75, tone));
    color = mix(color, vec3(1.0, 0.92, 0.74), 0.55 * exp(-height * height * 45.0));  // zona ecuatorial clara
    color = mix(color, vec3(0.55, 0.57, 0.52), 0.65 * smoothstep(0.78, 0.99, abs(height)));
    // Corriente en chorro hexagonal del polo norte.
    if (height > 0.9) {
        float side = mod(longitude + 0.5236, 1.0472) - 0.5236;
        float hexagon = level * cos(side) / 0.225;
        color *= 1.0 - 0.13 * smoothstep(1.10, 0.97, hexagon) * smoothstep(0.76, 0.95, hexagon);
        color *= 1.0 - 0.10 * smoothstep(1.0, 0.80, hexagon);
    }

    float facing = dot(up, sun);
    float day = smoothstep(-0.04, 0.12, facing) * pow(max(facing, 0.0), 0.8);
    float limb = pow(max(-dot(up, look), 0.0), 0.35);
    vec3 light = vec3(1.0) * day * sunOnPlanet(p) * 1.05;
    light += vec3(0.055, 0.047, 0.036) * smoothstep(-0.5, 0.4, dot(up, axis) * sign(dot(sun, axis)));  // luz de los anillos
    return color * light * limb;
}

// Lo que se ve de Saturno en un tramo recto, desde origin hacia look. travelled: camino ya
// recorrido. Suma a color y resta a open; devuelve la distancia a lo primero opaco, o -1.
float seeSaturn(vec3 origin, vec3 look, float reach, float travelled, float pixel, inout vec3 color, inout float open) {
    float hit = -1.0;
    float ground = 1e9;
    vec3 o = rounded(origin), d = rounded(look);
    float a = dot(d, d), b = dot(o, d) / a;
    float root = b * b - (dot(o, o) - 1.0) / a;
    if (root > 0.0) {
        float t = -b - sqrt(root);
        if (t > 0.0 && t <= reach) ground = t;
    }
    float slope = dot(look, axis);
    float t = -dot(origin, axis) / (abs(slope) < 1e-6 ? 1e-6 : slope);
    if (t > 0.0 && t <= min(reach, ground)) {
        vec3 p = origin + look * t;
        float x = length(p);
        if (x > RINGS_IN - 0.02 && x < RINGS_OUT + 0.02) {
            // Vistos de lado, un pixel abarca mas radio.
            float along = abs(dot(look, p / x)) / max(abs(slope), 0.01);
            float w = pixel * (travelled + t) * (1.0 + along);
            float tilt = max(abs(slope), 0.03), high = max(abs(dot(sun, axis)), 0.03);
            float depth = ringDepth(x, w);
            float cover = 1.0 - exp(-depth / tilt);
            // La cara iluminada refleja; la otra solo deja pasar algo de luz.
            bool lit = slope * dot(sun, axis) < 0.0;
            float light = lit ? 0.45 + 0.55 * (1.0 - exp(-depth * 1.6)) : 0.55 * exp(-depth * 0.7 / high) + 0.04;
            color += open * cover * ringColor(x) * light * (sunOnRings(p) * 0.98 + 0.012);
            open *= 1.0 - cover;
            if (cover > 0.5) hit = t;
        }
    }
    if (ground < 1e8) {
        vec3 p = origin + look * ground;
        color += open * planetSurface(p, look, pixel * (travelled + ground) / max(-dot(normalize(rounded(rounded(p))), look), 0.08));
        open = 0.0;
        if (hit < 0.0) hit = ground;
    }
    return hit;
}

// Superficie del mar: olas de Gerstner mas una ola gigante. La misma formula esta en
// Ocean.cpp, para que la nave toque el agua que se ve.
const int WAVES = 8;
uniform vec4 waves[WAVES];   // direccion (x, z), amplitud y longitud
uniform float phases[WAVES];
uniform vec4 giant;          // direccion (x, z), posicion de la cresta y altura
uniform vec4 giantShape;     // ancho por delante, por detras, separacion entre olas e inclinacion
uniform vec2 giantSway;      // variacion a lo largo de la cresta: numero de onda y fase

struct Water {
    vec3 moved;    // desplazamiento
    vec3 normal;
    float squeeze; // menos de 1: la superficie se aprieta, y ahi rompe
    float swell;   // altura de la ola gigante, de 0 a 1
    float ahead;   // distancia por delante de su cresta
};

// base: punto de la rejilla. spacing: detalle disponible; las olas mas finas se apagan.
Water waterAt(vec2 base, float spacing) {
    vec3 moved = vec3(0.0);
    vec3 px = vec3(1.0, 0.0, 0.0), pz = vec3(0.0, 0.0, 1.0);
    for (int i = 0; i < WAVES; i++) {
        vec2 d = waves[i].xy;
        float k = 6.2831853 / waves[i].w;
        float a = waves[i].z * (1.0 - smoothstep(0.15, 0.4, spacing / waves[i].w));
        float angle = k * dot(d, base) + phases[i];
        float s = sin(angle), c = cos(angle);
        moved += vec3(d.x * a * c, a * s, d.y * a * c);
        px += vec3(-d.x * d.x * s, d.x * c, -d.x * d.y * s) * a * k;
        pz += vec3(-d.x * d.y * s, d.y * c, -d.y * d.y * s) * a * k;
    }
    float squeeze = px.x * pz.z - px.z * pz.x;

    vec2 g = giant.xy;
    float along = dot(g, base) + giant.z;
    along -= giantShape.z * floor(along / giantShape.z + 0.5);
    float width = along > 0.0 ? giantShape.x : giantShape.y;
    float swell = exp(-along * along / (width * width));
    float h = giant.w * swell * (0.88 + 0.12 * sin(giantSway.x * dot(vec2(-g.y, g.x), base) + giantSway.y));
    float slope = -2.0 * along / (width * width) * h;
    vec3 rise = vec3(g.x * giantShape.w, 1.0, g.y * giantShape.w);
    moved += rise * h;
    px += rise * slope * g.x;
    pz += rise * slope * g.y;
    return Water(moved, normalize(cross(pz, px)), squeeze, swell, along);
}

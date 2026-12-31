// Comun a los trazadores de rayos curvos.
in vec3 ray;

uniform vec3 viewForward;
uniform vec3 toCenter;    // de la camara al objeto, en radios del objeto
uniform float radius;     // en unidades del mundo
uniform vec2 clipPlanes;  // cercano y lejano

out vec4 finalColor;

// distance: en radios, medida en linea recta. Permite que la nave y los
// asteroides se dibujen delante o detras.
float depthOf(vec3 direction, float distance) {
    float z = distance * radius * dot(direction, normalize(viewForward));
    z = clamp(z, clipPlanes.x, clipPlanes.y);
    return (1.0 / clipPlanes.x - 1.0 / z) / (1.0 / clipPlanes.x - 1.0 / clipPlanes.y);
}

// Anillo singular: si esa mirada ve el universo contrario al de la camara, porque atraviesa el disco
// que encierra. beyond: 1 si la camara esta en el antiverso. Devuelve si lo que ve es el antiverso.
bool seesAntiverse(vec3 eye, vec3 direction, vec3 axis, float ring, int beyond) {
    float height = dot(eye, axis), climb = dot(direction, axis);
    bool through = height * climb < 0.0 && length(eye - direction * (height / climb)) < ring;
    return (beyond == 1) != through;
}

// Donde el cielo se ve comprimido, promedia varias muestras para que no parpadee.
vec3 sampleSky(samplerCube sky, vec3 direction, vec3 dx, vec3 dy) {
    vec3 color = texture(sky, direction).rgb;
    float footprint = max(length(dx), length(dy));
    if (footprint < 0.003 || footprint > 0.5) return color;
    for (int i = 0; i < 4; i++) {
        vec2 offset = vec2(i < 2 ? 0.375 : -0.375, (i & 1) == 0 ? 0.125 : -0.125);
        if (i > 1) offset.y = -offset.y;
        color += texture(sky, direction + dx * offset.x + dy * offset.y * 3.0).rgb;
    }
    return color * 0.2;
}

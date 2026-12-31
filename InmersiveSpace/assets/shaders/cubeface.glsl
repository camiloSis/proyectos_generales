// Caras de un cubemap dibujadas en la GPU. La direccion sale del pixel, asi que las
// caras vecinas coinciden en sus bordes.
uniform sampler2D texture0;  // nivel anterior, mas grande; en el nivel 0, la imagen de origen si la hay
uniform int face;
uniform int level;           // 0 dibuja; los demas reducen el anterior a la mitad
uniform float size;

// Direccion de un punto de la cara, en pixeles.
vec3 faceDirection(vec2 pixel) {
    vec2 q = pixel / size * 2.0 - 1.0;
    return normalize(face == 0   ? vec3(1.0, -q.y, -q.x)
                     : face == 1 ? vec3(-1.0, -q.y, q.x)
                     : face == 2 ? vec3(q.x, 1.0, q.y)
                     : face == 3 ? vec3(q.x, -1.0, -q.y)
                     : face == 4 ? vec3(q.x, -q.y, 1.0)
                                 : vec3(-q.x, -q.y, -1.0));
}

vec4 halvePrevious() {
    ivec2 p = ivec2(gl_FragCoord.xy) * 2;
    return 0.25 * (texelFetch(texture0, p, 0) + texelFetch(texture0, p + ivec2(1, 0), 0) +
                   texelFetch(texture0, p + ivec2(0, 1), 0) + texelFetch(texture0, p + ivec2(1, 1), 0));
}

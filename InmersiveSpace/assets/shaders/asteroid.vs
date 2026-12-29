#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in mat4 instanceTransform;

uniform mat4 mvp;
uniform vec4 lens;   // agujero negro: centro y radio; w = 0, no hay
uniform vec3 viewPosition;
uniform vec4 light;  // w = 1: posicion; w = 0: direccion

out vec2 uv;
out vec3 normal;
out vec3 toSun;

// Posicion aparente de un punto situado detras del agujero (lente delgada).
// Al aplicarla por vertice, las rocas se estiran en arcos.
vec3 bent(vec3 point) {
    vec3 toLens = lens.xyz - viewPosition;
    float near = length(toLens);
    vec3 axis = toLens / near;
    vec3 ray = point - viewPosition;
    float depth = dot(ray, axis);
    if (lens.w <= 0.0 || depth <= near) return point;
    vec3 offset = (ray - axis * depth) * near / depth;
    float beta = max(length(offset), 0.001);
    float theta = 0.5 * (beta + sqrt(beta * beta + 8.0 * lens.w * (depth - near) * near / depth));
    return viewPosition + (axis + offset * (theta / beta / near)) * depth;
}

void main() {
    uv = vertexTexCoord;
    // Cofactores: con las rocas estiradas por la marea la escala no es uniforme.
    mat3 m = mat3(instanceTransform);
    normal = mat3(cross(m[1], m[2]), cross(m[2], m[0]), cross(m[0], m[1])) * vertexNormal;
    vec4 world = instanceTransform * vec4(vertexPosition, 1.0);
    toSun = normalize(light.xyz - light.w * world.xyz);
    gl_Position = mvp * vec4(bent(world.xyz), 1.0);
}

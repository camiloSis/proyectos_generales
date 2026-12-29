#version 330

in vec3 world;

uniform vec3 viewPosition;
uniform vec3 center;
uniform vec3 sunDirection;
uniform float radius;     // del planeta
uniform float thickness;  // fraccion del radio
uniform vec4 atmosphere;

out vec4 finalColor;

void main() {
    // Altura minima a la que la linea de vision pasa sobre el planeta.
    vec3 ray = normalize(world - viewPosition);
    vec3 toCenter = center - viewPosition;
    vec3 closest = ray * dot(toCenter, ray) - toCenter;
    float height = (length(closest) / radius - 1.0) / thickness;
    if (height < 0.0) discard;  // dentro del disco ya la dibuja el planeta
    float density = pow(clamp(1.0 - height, 0.0, 1.0), 2.5);
    float day = smoothstep(-0.35, 0.6, dot(normalize(closest), sunDirection));
    finalColor = vec4(atmosphere.rgb, density * day * atmosphere.a);
}

#version 330

in vec2 uv;
in vec3 world;
in vec3 normal;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 sunDirection;
uniform vec3 viewPosition;
uniform vec4 atmosphere;  // color e intensidad
uniform float emission;   // brillo propio de la lava

out vec4 finalColor;

void main() {
    vec4 surface = texture(texture0, uv) * colDiffuse;
    vec3 n = normalize(normal);
    vec3 v = normalize(viewPosition - world);
    float light = dot(n, sunDirection);
    // El borde entre dia y noche es suave y la noche no llega a negro.
    float day = smoothstep(-0.15, 0.85, light);
    vec3 color = surface.rgb * (vec3(0.05, 0.055, 0.08) + vec3(1.15, 1.1, 1.0) * day);

    // Bruma: se ve mas aire cuanto mas rasante es la mirada.
    float haze = pow(1.0 - max(dot(n, v), 0.0), 3.0);
    color = mix(color, atmosphere.rgb * (0.08 + 1.1 * day), haze * atmosphere.a);
    color += surface.rgb * emission * smoothstep(0.25, 0.6, surface.r - surface.b);
    finalColor = vec4(color, surface.a);
}

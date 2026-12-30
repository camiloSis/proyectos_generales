#version 330

// Escena HDR + resplandor, compresión del brillo (tone mapping) y gamma.
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform sampler2D cercano;
uniform sampler2D lejano;
uniform float exposicion;
uniform int cine;

const float BLANCO = 9.0;  // luminancia que se ve blanca

// ACES: ajuste de Stephen Hill a la curva RRT + ODT, con sus cambios de espacio de color.
vec3 aces(vec3 c) {
    const mat3 ENTRADA = mat3(0.59719, 0.07600, 0.02840, 0.35458, 0.90834, 0.13383, 0.04823, 0.01566, 0.83777);
    const mat3 SALIDA = mat3(1.60475, -0.10208, -0.00327, -0.53108, 1.10813, -0.07276, -0.07367, -0.00605, 1.07602);
    c = ENTRADA * c;
    c = (c * (c + 0.0245786) - 0.000090537) / (c * (0.983729 * c + 0.4329510) + 0.238081);
    return clamp(SALIDA * c, 0.0, 1.0);
}

vec3 reinhard(vec3 color) {
    // Extendido y sobre la luminancia: conserva el color y deja detalle en lo muy
    // brillante. Lo que aun así pasa de 1 se acerca al blanco.
    float luz = max(dot(color, vec3(0.2126, 0.7152, 0.0722)), 1e-6);
    color *= (1.0 + luz / (BLANCO * BLANCO)) / (1.0 + luz);
    float exceso = max(max(color.r, color.g), max(color.b, 1.0));
    return mix(color / exceso, vec3(1.0), 1.0 - 1.0 / exceso);
}

void main() {
    vec3 color = texture(texture0, fragTexCoord).rgb * exposicion;
    if (cine == 1) {
        // "cercano" ya reúne todos los niveles del resplandor.
        color = aces(color + texture(cercano, fragTexCoord).rgb * 1.25);
    } else {
        color += texture(cercano, fragTexCoord).rgb * 0.10 + texture(lejano, fragTexCoord).rgb * 0.035;
        color = reinhard(color);
    }
    color = pow(max(color, 0.0), vec3(1.0 / 2.2));
    // Un poco de ruido evita escalones en los degradados oscuros.
    color += (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0;
    finalColor = vec4(color, 1.0);
}

#version 330

// Escena HDR + resplandor, compresión del brillo (tone mapping) y gamma.
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform sampler2D cercano;
uniform sampler2D lejano;
uniform float exposicion;

const float BLANCO = 9.0;  // luminancia que se ve blanca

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
    color += texture(cercano, fragTexCoord).rgb * 0.10 + texture(lejano, fragTexCoord).rgb * 0.035;
    color = reinhard(color);
    color = pow(max(color, 0.0), vec3(1.0 / 2.2));
    // Un poco de ruido evita escalones en los degradados oscuros.
    color += (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0;
    finalColor = vec4(color, 1.0);
}

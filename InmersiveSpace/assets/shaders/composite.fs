#version 330

in vec2 fragTexCoord;

uniform sampler2D texture0;
uniform sampler2D bloomNear;
uniform sampler2D bloomFar;
uniform float bloomStrength;

out vec4 finalColor;

void main() {
    vec3 color = texture(texture0, fragTexCoord).rgb;
    color += (texture(bloomNear, fragTexCoord).rgb + texture(bloomFar, fragTexCoord).rgb) * bloomStrength;
    // Deja igual lo oscuro y comprime solo lo muy brillante.
    vec3 bright = max(color - 0.7, 0.0);
    color = min(color, 0.7) + 0.3 * (1.0 - exp(-bright / 0.3));
    vec2 centered = fragTexCoord - 0.5;
    color *= 1.0 - 0.35 * dot(centered, centered);
    finalColor = vec4(color, 1.0);
}

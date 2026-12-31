#version 330

// Desenfoque gaussiano en una dirección.
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 paso;

void main() {
    vec3 suma = texture(texture0, fragTexCoord).rgb * 0.227027;
    // Entre dos píxeles la tarjeta promedia: con 4 lecturas se cubren 8.
    suma += (texture(texture0, fragTexCoord + paso * 1.384615).rgb + texture(texture0, fragTexCoord - paso * 1.384615).rgb) * 0.316216;
    suma += (texture(texture0, fragTexCoord + paso * 3.230769).rgb + texture(texture0, fragTexCoord - paso * 3.230769).rgb) * 0.070270;
    finalColor = vec4(suma, 1.0);
}

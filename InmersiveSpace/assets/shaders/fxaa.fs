#version 330

// Suavizado de bordes: el destino intermedio no admite MSAA.
in vec2 fragTexCoord;

uniform sampler2D texture0;
uniform vec2 texel;

out vec4 finalColor;

float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }

void main() {
    vec3 middle = texture(texture0, fragTexCoord).rgb;
    float nw = luma(texture(texture0, fragTexCoord + vec2(-1, -1) * texel).rgb);
    float ne = luma(texture(texture0, fragTexCoord + vec2(1, -1) * texel).rgb);
    float sw = luma(texture(texture0, fragTexCoord + vec2(-1, 1) * texel).rgb);
    float se = luma(texture(texture0, fragTexCoord + vec2(1, 1) * texel).rgb);
    float m = luma(middle);
    float low = min(m, min(min(nw, ne), min(sw, se)));
    float high = max(m, max(max(nw, ne), max(sw, se)));
    if (high - low < max(0.04, high * 0.12)) {
        finalColor = vec4(middle, 1.0);
        return;
    }
    vec2 dir = vec2(-((nw + ne) - (sw + se)), (nw + sw) - (ne + se));
    float reduce = max((nw + ne + sw + se) * 0.03125, 0.0078125);
    dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + reduce), -8.0, 8.0) * texel;
    vec3 a = 0.5 * (texture(texture0, fragTexCoord - dir / 6.0).rgb + texture(texture0, fragTexCoord + dir / 6.0).rgb);
    vec3 b = a * 0.5 + 0.25 * (texture(texture0, fragTexCoord - dir * 0.5).rgb + texture(texture0, fragTexCoord + dir * 0.5).rgb);
    float lb = luma(b);
    finalColor = vec4(lb < low || lb > high ? a : b, 1.0);
}

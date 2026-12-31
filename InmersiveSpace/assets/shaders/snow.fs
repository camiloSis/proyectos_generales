#version 330

in vec2 corner;
in float strength;
out vec4 finalColor;

void main() {
    float soft = exp(-dot(corner, corner) * 3.0) - 0.05;
    finalColor = vec4(vec3(0.80, 0.85, 0.90), clamp(soft * strength, 0.0, 1.0));
}

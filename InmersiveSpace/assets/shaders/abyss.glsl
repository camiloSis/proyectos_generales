// Fondo del teseracto: un resplandor tenue, distinto en cada eje del tiempo.
vec3 abyss(vec3 d) {
    vec3 a = pow(abs(d), vec3(3.0));
    return vec3(0.020, 0.017, 0.030) + vec3(0.150, 0.088, 0.036) * a.x + vec3(0.030, 0.090, 0.100) * a.y + vec3(0.085, 0.062, 0.135) * a.z;
}

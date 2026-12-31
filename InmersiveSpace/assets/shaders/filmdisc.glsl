// Disco cinematografico, comun a blackhole.fs y kerr.fs. Quien lo incluye define
// orbitPace(r), la velocidad angular respecto al borde interior.
// La luz y el color se miden desde 3 radios, el borde interior sin giro.

uniform float heat;     // 0: aspecto de pelicula; 1: color segun la temperatura
uniform float hottest;  // kelvin en el borde interior

// Color de un cuerpo negro (ajuste de T. Helland).
vec3 glow(float kelvin) {
    float t = clamp(kelvin, 1000.0, 40000.0) / 100.0;
    if (t > 66.0) return vec3(1.2929 * pow(t - 60.0, -0.1332), 1.1299 * pow(t - 60.0, -0.0755), 1.0);
    return clamp(vec3(1.0, 0.39008 * log(t) - 0.63184, t > 19.0 ? 0.5432 * log(t - 10.0) - 1.1963 : 0.0), 0.0, 1.0);
}

// Una capa de vetas; se apaga cuando son mas finas que un pixel. width: radios por pixel.
float streak(vec2 around, float r, float turns, float fineness, float width) {
    float seen = 1.0 - smoothstep(0.3, 1.1, width * fineness);
    return seen > 0.0 ? mix(0.5, noise(vec3(around * turns, r * fineness)), seen) : 0.5;
}

// Vetas largas y finas a lo largo de las orbitas.
float filaments(float r, float angle, float phase, float width) {
    float turned = angle - phase * orbitPace(r);
    vec2 around = vec2(cos(turned), sin(turned));
    return streak(around, r, 1.3, 1.7, width) * 0.34 + streak(around, r + 40.0, 2.0, 5.5, width) * 0.30
         + streak(around, r + 80.0, 3.2, 17.0, width) * 0.22 + streak(around, r + 120.0, 5.0, 48.0, width) * 0.14;
}

// Con heat 0 brilla por cercania, no por calor.
vec4 filmGas(float r, float angle, float width, float shift) {
    float cycle = 9.0;
    float a = fract(time * discRate / cycle);
    float b = fract(a + 0.5);
    float gas = mix(filaments(r, angle, a * cycle, width), filaments(r, angle + 2.0, b * cycle, width), abs(2.0 * a - 1.0));
    float along = clamp((r - 3.0) / (discOuter - 3.0), 0.0, 1.0);
    float veil = smoothstep(0.30, 0.68, gas);
    // Hacia afuera quedan solo las vetas mas densas.
    float body = smoothstep(discInner, discInner * 1.05, r) * (1.0 - smoothstep(0.5, 1.0, along + (0.5 - gas) * 0.5));
    float warmth = (1.0 - 0.75 * along) * (0.72 + 0.5 * veil) * shift;
    vec3 color = mix(discColor * vec3(0.80, 0.34, 0.16), discColor, smoothstep(0.15, 0.75, warmth));
    color = mix(color, vec3(1.0, 0.96, 0.90), smoothstep(0.75, 1.5, warmth) * 0.8);
    float light = (0.18 + 1.25 * veil * veil) * pow(min(3.0 / r, 1.0), 1.1) * 1.65 * pow(shift, 3.0);
    if (heat > 0.0) {
        // Un disco delgado se enfria hacia afuera como r^(-3/4); el corrimiento cambia su temperatura aparente.
        float kelvin = hottest * pow(discInner / r, 0.75) * shift;
        vec3 hot = glow(kelvin) * light * clamp(kelvin / 5000.0, 0.12, 2.2);
        // Sin quemarse del todo: que se distingan las vetas y el tono azulado.
        hot /= 1.0 + 0.4 * max(hot.r, hot.b);
        return vec4(mix(color * light, hot, heat), clamp(body * (0.45 + 0.6 * veil), 0.0, 0.97));
    }
    return vec4(color * light, clamp(body * (0.45 + 0.6 * veil), 0.0, 0.97));
}

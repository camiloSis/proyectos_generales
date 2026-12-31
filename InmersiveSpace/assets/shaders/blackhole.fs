#version 330

// Agujero negro sin rotacion. Cada pixel sigue su rayo de luz hacia atras por
// una geodesica nula de Schwarzschild. En su plano orbital, con u = rs / r:
//     u'' = -u + 3/2 u^2
// Longitudes en radios de Schwarzschild.
uniform samplerCube skyHere;
uniform float time;
uniform float stillness;  // 1: observador quieto; 0: en caida libre (dentro del horizonte, siempre)

uniform int hasDisc;
uniform vec3 discAxis;
uniform vec3 discSide;   // origen de los angulos
uniform float discInner;
uniform float discOuter;
uniform vec3 discColor;
uniform float discRate;  // radianes por segundo en el borde interior
uniform int cinematic;   // vetas finas y color segun la distancia
uniform float shifting;  // 0: sin corrimiento de color ni de brillo
uniform vec4 hotSpot;    // materia recien caida: posicion y brillo
uniform int white;       // agujero blanco: del horizonte solo sale luz
uniform float halo;      // resplandor de un cuasar

uniform vec4 star;       // companera: posicion respecto al agujero y radio; w = 0, no hay
uniform float starStretch;  // alargada hacia el agujero por la marea
uniform vec3 starColor;
uniform vec2 starLook;   // celdas y actividad

#include "lens.glsl"
#include "star.glsl"

const float PI = 3.14159265;
// Con estos pasos el angulo final se aparta 0,012 grados del exacto; un pixel mide 0,08.
const int MAX_STEPS = 80;
const float MAX_TURN = 0.25;  // radianes por paso
const float MAX_RISE = 0.2;   // cambio de u por paso

float bend(float u) { return u * (1.5 * u - 1.0); }

// Gas en capas que giran a distinta velocidad.
// detail: 0 cuando las vetas serian mas finas que un pixel.
float swirl(float r, float angle, float phase, float detail) {
    // Misma velocidad angular que la fisica del juego (Paczynski-Wiita).
    float turned = angle - phase * 3.4641 / (sqrt(r) * (r - 1.0));
    vec3 p = vec3(cos(turned), sin(turned), 0.0);
    float s = r / discOuter;
    float coarse = mix(0.5, noise(vec3(p.xy * 4.0, s * 18.0)), min(detail * 2.5, 1.0));
    return coarse * 0.6 + mix(0.5, noise(vec3(p.xy * 9.0, s * 46.0)), detail) * 0.4;
}

// Vueltas respecto al borde interior: la fisica del juego (Paczynski-Wiita).
float orbitPace(float r) { return 3.4641 / (sqrt(r) * (r - 1.0)); }

#include "filmdisc.glsl"

// Color y opacidad del disco donde lo cruza el rayo. travel: direccion del
// rayo trazado, medida por un observador quieto en ese punto.
vec4 discGas(vec3 p, vec3 travel, float observerRate, float pixel) {
    float r = length(p);
    if (r < discInner || r > discOuter) return vec4(0.0);
    vec3 out1 = p / r;
    vec3 side2 = cross(discAxis, discSide);
    float angle = atan(dot(out1, side2), dot(out1, discSide));

    float smear = pixel / max(abs(dot(travel, discAxis)), 0.02) * 46.0 / discOuter;
    float detail = 1.0 - smoothstep(0.25, 1.2, smear);

    // Orbita circular: a 3 radios el gas va a la mitad de la velocidad de la luz.
    float beta = sqrt(0.5 / (r - 1.0));
    vec3 motion = cross(discAxis, out1);
    float doppler = sqrt(1.0 - beta * beta) / (1.0 + beta * dot(travel, motion));
    // Incluye el corrimiento gravitatorio. Al borde de la zona negra tiende a infinito: se limita.
    float shift = min(doppler * sqrt(1.0 - 1.0 / r) / observerRate, 3.0);
    if (cinematic == 1) return filmGas(r, angle, pixel / max(abs(dot(travel, discAxis)), 0.02), mix(1.0, shift, shifting));

    // Dos fases alternadas: el remolino no se enrolla sin limite.
    float cycle = 9.0;  // radianes que gira el borde interior en cada fase
    float a = fract(time * discRate / cycle);
    float b = fract(a + 0.5);
    float gas = mix(swirl(r, angle, a * cycle, detail), swirl(r, angle, b * cycle + 3.0, detail), abs(2.0 * a - 1.0));

    // Perfil de disco delgado: se apaga en el borde interior y decae hacia afuera.
    float x = discInner / r;
    float heat = pow(x, 0.75) * pow(max(1.0 - sqrt(x * 0.985), 0.0), 0.25) * 2.05;
    float warmth = heat * shift;
    vec3 color = mix(discColor * vec3(0.95, 0.38, 0.22), discColor, smoothstep(0.35, 0.85, warmth));
    color = mix(color, vec3(1.0), smoothstep(0.85, 1.7, warmth) * 0.65);

    float density = 0.12 + 1.35 * gas * gas * 1.5;
    float edge = smoothstep(discInner, discInner * 1.06, r) * (1.0 - smoothstep(0.55, 1.0, r / discOuter));
    float light = pow(heat, 2.0) * pow(shift, 3.0) * density * 1.05;
    // Un golpe de materia calienta una zona que gira y se estira en arco.
    if (hotSpot.w < 0.01) return vec4(color * light, clamp(edge * (0.35 + 0.6 * density), 0.0, 0.96));
    float spread = acos(clamp(dot(out1, normalize(hotSpot.xyz)), -1.0, 1.0));
    float ring = (r - length(hotSpot.xyz)) / 0.8;
    light *= 1.0 + hotSpot.w * (0.35 + 5.0 * exp(-spread * spread * 1.6 - ring * ring));
    return vec4(color * light, clamp(edge * (0.35 + 0.6 * density), 0.0, 0.96));
}

// Rayos de luz que fluyen hacia fuera. around: direccion en torno al centro de la vista;
// edge: 0 en el centro y 1 en el borde de lo que seria la sombra.
float whiteRays(vec2 around, float edge) {
    float flow = edge * 1.1 - time * 0.55;
    return noise(vec3(around * 5.0, flow)) * 0.45 + noise(vec3(around * 13.0, flow * 1.4 + 5.0)) * 0.35 +
           noise(vec3(around * 31.0, flow * 1.8 + 9.0)) * 0.2;
}

// Lo que sale del horizonte de un agujero blanco. p: punto donde nace el rayo.
vec3 whiteLight(vec3 p, vec2 around, float edge, float D) {
    float boil = noise(p * 5.0 + vec3(0.0, 0.0, time * 0.3)) * 0.6 + noise(p * 12.0 - vec3(0.0, time * 0.5, 0.0)) * 0.4;
    // Hacia el centro los rayos se juntarian: alli solo se ve el gas.
    float rays = mix(0.5, whiteRays(around, edge), smoothstep(0.05, 0.45, edge));
    float gas = smoothstep(0.25, 0.75, mix(boil, rays, 0.65));
    vec3 color = mix(vec3(1.0, 0.98, 0.94), discColor, clamp(edge * edge * 0.75 + 0.9 * (1.0 - gas) - 0.1, 0.0, 1.0));
    float light = 0.62 + 0.7 * gas + 0.5 * exp(-edge * edge * 9.0) + 0.9 * smoothstep(0.93, 1.0, edge);
    // De cerca llena la vista: se atenua como lo haria una camara.
    return color * light * mix(0.9, 1.0, smoothstep(1.0, 6.0, D));
}

void main() {
    vec3 direction = normalize(ray);
    float D = length(toCenter);
    vec3 outward = -toCenter / D;
    // Aberracion: de la mirada de este observador a la de quien cae libremente desde el
    // infinito (Painleve-Gullstrand), que vale a los dos lados del horizonte.
    float fall = sqrt(1.0 / D);
    float w = D > 1.0 ? stillness * fall : 0.0;
    float slow = sqrt(1.0 - w * w);
    float seenCos = dot(direction, outward);
    vec3 look = normalize(outward * (seenCos - w) + (direction - outward * seenCos) * slow);
    float inwardCos = -dot(look, outward);
    vec3 across = look + outward * inwardCos;
    float sine = max(length(across), 1e-4);
    vec3 sideways = across / sine;  // con outward forma el plano del rayo

    // Energia del foton si quien cae lo mide con frecuencia 1. Con energy <= 0 (solo dentro)
    // no puede llegar luz de fuera desde esa direccion.
    float energy = 1.0 - fall * inwardCos;
    bool lit = energy > 1e-4;
    float rate = max(energy, 1e-4) * slow / (1.0 - w * inwardCos);  // energia / frecuencia observada
    float u = 1.0 / D;
    float du = (inwardCos - fall) / (D * sine);
    float conserved = pow(energy / (D * sine), 2.0);  // du^2 + u^2 - u^3
    float phi = 0.0;

    // El rayo cruza el plano del disco cada media vuelta.
    float crossing = atan(-dot(outward, discAxis), dot(sideways, discAxis));
    if (crossing <= 0.0) crossing += PI;

    vec3 color = vec3(0.0);
    float open = 1.0;       // luz que aun deja pasar lo que esta delante
    float hit = -1.0;       // distancia a lo primero opaco
    bool escaped = false;
    int images = 0;
    vec3 position = outward * D;

    vec3 axis = star.w > 0.0 ? normalize(star.xyz) : vec3(0.0);
    float squeeze = 1.0 / starStretch - 1.0;

    for (int i = 0; i < MAX_STEPS && lit; i++) {
        float h = min(MAX_TURN, MAX_RISE * max(u, 1.0) / max(abs(du), 1e-3));
        float k1 = bend(u);
        float u2 = u + 0.5 * h * du, d2 = du + 0.5 * h * k1, k2 = bend(u2);
        float u3 = u + 0.5 * h * d2, d3 = du + 0.5 * h * k2, k3 = bend(u3);
        float u4 = u + h * d3, d4 = du + h * k3, k4 = bend(u4);
        float nextU = u + h / 6.0 * (du + 2.0 * d2 + 2.0 * d3 + d4);
        float nextDu = du + h / 6.0 * (k1 + 2.0 * k2 + 2.0 * k3 + k4);

        // Dentro del horizonte du^2 y u^3 son enormes y casi iguales: 32 bits no alcanzan.
        if (nextU > 1.0 && nextDu < 0.0) nextDu = -sqrt(conserved + nextU * nextU * (nextU - 1.0));

        // u = 0 es el infinito.
        escaped = nextU <= 0.0;
        float span = escaped ? h * u / (u - nextU) : h;

        float nearDisc = 1e9;
        vec4 gas = vec4(0.0);
        vec3 discPoint;
        if (hasDisc == 1 && crossing <= phi + span) {
            float t = (crossing - phi) / h, t1 = 1.0 - t;
            float uc = t1 * t1 * (1.0 + 2.0 * t) * u + t * t * (3.0 - 2.0 * t) * nextU + h * t * t1 * (t1 * du - t * nextDu);
            float slope = mix(du, nextDu, t);
            if (uc > 1.0 / discOuter && uc < 1.0 / discInner) {
                vec3 radial = cos(crossing) * outward + sin(crossing) * sideways;
                vec3 forward = -sin(crossing) * outward + cos(crossing) * sideways;
                vec3 travel = normalize(forward - radial * (slope / (uc * sqrt(1.0 - uc))));
                discPoint = radial / uc;
                // Las imagenes repetidas estan cada vez mas comprimidas.
                float pixel = 0.0016 * (length(discPoint - outward * D) + 1.0) * pow(6.0, float(images));
                gas = discGas(discPoint, travel, rate, pixel);
                nearDisc = length(discPoint - position);
            }
            crossing += PI;
            images++;
        }

        float end = phi + span;
        vec3 heading = cos(end) * outward + sin(end) * sideways;
        vec3 next = heading / max(nextU, 1e-5);
        if (star.w > 0.0) {
            // En el espacio plano estos tramos son exactamente rectos.
            vec3 chord = next - position;
            float reach = escaped ? 1e9 : length(chord);
            vec3 along = escaped ? heading : chord / reach;
            // Elipsoide: se resuelve como esfera en un espacio comprimido hacia el agujero.
            vec3 offset = position - star.xyz;
            offset += axis * dot(offset, axis) * squeeze;
            vec3 pace = along + axis * dot(along, axis) * squeeze;
            float a = dot(pace, pace);
            float b = dot(offset, pace) / a;
            float root = b * b - (dot(offset, offset) - star.w * star.w) / a;
            float t = -b - sqrt(max(root, 0.0));
            if (root > 0.0 && t > 0.0 && t < reach) {
                if (nearDisc < t) {
                    color += open * gas.a * gas.rgb;
                    open *= 1.0 - gas.a;
                }
                vec3 point = position + along * t;
                vec3 n = (offset + pace * t) / star.w;
                vec3 facing = normalize(n + axis * dot(n, axis) * squeeze);
                color += open * starSurface(n, max(-dot(facing, along), 0.0), starColor, starLook.x, starLook.y, time);
                open = 0.0;
                if (hit < 0.0) hit = length(point - outward * D);
                break;
            }
        }
        if (nearDisc < 1e8) {
            color += open * gas.a * gas.rgb;
            open *= 1.0 - gas.a;
            if (hit < 0.0 && open < 0.5) hit = length(discPoint - outward * D);
            if (open < 0.02) break;
        }

        phi = end;
        if (escaped) break;
        // Dentro de la esfera de fotones y bajando: ya no puede salir.
        if (white == 1 ? nextU >= 1.0 : nextU > 0.6667 && nextDu > 0.0) {
            // El punto exacto del horizonte del que salio.
            if (white == 1) phi -= h * clamp((nextU - 1.0) / max(nextU - u, 1e-5), 0.0, 1.0);
            break;
        }
        u = nextU;
        du = nextDu;
        position = next;
    }

    vec3 final = cos(phi) * outward + sin(phi) * sideways;
    vec3 dx = dFdx(final), dy = dFdy(final);
    if (escaped) {
        color += open * sampleSky(skyHere, final, dx, dy);
    } else if (hit < 0.0) {
        hit = D + 0.9;  // sombra: tapa lo que hay detras, no el chorro de este lado
    }
    float edge = sine * D / (2.6 * max(energy, 1e-4));  // 1 en el borde de la sombra
    if (white == 1) {
        // Ejes fijos en torno a la linea de vision: no saltan salvo mirando desde un polo.
        vec3 pole = abs(outward.y) < 0.95 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
        vec3 east = normalize(cross(pole, outward));
        vec2 around = vec2(dot(sideways, east), dot(sideways, cross(outward, east)));
        // Angulo de la vista respecto al del borde, que de cerca pasa de 90 grados. Se calcula para
        // quien esta quieto y se pasa a este observador.
        float sinEdge = 2.598076 * sqrt(max(1.0 - 1.0 / D, 0.0)) / D;
        float cosEdge = sqrt(max(1.0 - sinEdge * sinEdge, 0.0)) * (D < 1.5 ? -1.0 : 1.0);
        cosEdge = (cosEdge + fall) / (1.0 + fall * cosEdge);
        cosEdge = (cosEdge - w) / (1.0 - w * cosEdge);
        edge = acos(clamp(-seenCos, -1.0, 1.0)) / max(acos(clamp(cosEdge, -1.0, 1.0)), 1e-3);
        if (!escaped) {
            color += whiteLight(cos(phi) * outward + sin(phi) * sideways, around, clamp(edge, 0.0, 1.0), D);
            hit = D;  // lo que hay detras queda tapado
        } else {
            float beyond = max(edge, 1.0) - 1.0;
            float rays = whiteRays(around, edge);
            color += open * discColor * halo * (1.1 * exp(-beyond * 5.0) + 0.9 * rays * rays * exp(-beyond * 1.1)) * mix(0.5, 1.0, smoothstep(1.0, 6.0, D));
        }
    } else if (escaped && inwardCos > 0.0) {
        color += open * discColor * halo * exp((1.0 - max(edge, 1.0)) * 0.55);
    }
    finalColor = vec4(clamp(color, 0.0, 30.0), 1.0);
    gl_FragDepth = hit < 0.0 ? 1.0 : depthOf(direction, hit);
}

#version 330

// La misma habitacion en otro instante. Cada pieza se mueve segun la hora de su celda.
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexTangent;  // eje de la pieza y su numero (ver TimeRoom.h)
in vec4 vertexColor;
in mat4 instanceTransform;  // columna 0: hora, crecimiento, libros y segundos; columna 3: centro

uniform mat4 mvp;

out vec3 place;
out vec3 local;
out vec3 normal;
out vec3 tint;
flat out int part;
flat out float hour;

const float TURN = 6.2831853;

vec2 spin(vec2 v, float angle) {
    float c = cos(angle), s = sin(angle);
    return vec2(v.x * c - v.y * s, v.x * s + v.y * c);
}

// 1 alrededor de esa hora.
float around(float h, float center, float width) {
    float d = abs(mod(h - center + 12.0, 24.0) - 12.0);
    return 1.0 - smoothstep(width * 0.6, width, d);
}

void main() {
    hour = instanceTransform[0].x;
    float growth = instanceTransform[0].y, books = instanceTransform[0].z, seconds = instanceTransform[0].w;
    part = int(vertexTangent.w + 0.5);
    vec3 pivot = vertexTangent.xyz;
    vec3 p = vertexPosition - pivot, n = vertexNormal;
    if (part == 1) {  // pendulo
        float angle = 0.30 * sin(TURN * seconds / 2.0);
        p.xy = spin(p.xy, angle);
        n.xy = spin(n.xy, angle);
    } else if (part == 2) {  // pelota
        float bounce = abs(sin(TURN * seconds / 3.2));
        float flat_ = 0.22 * (1.0 - smoothstep(0.0, 0.25, bounce));
        p.y = (p.y + 7.0) * (1.0 - flat_) - 7.0 + 5.5 * bounce;
        p.x += 4.0 * sin(TURN * seconds / 16.0);
    } else if (part == 3) {  // planta
        p *= mix(0.10, 1.0, smoothstep(0.0, 0.85, growth));
        p.x += 0.02 * p.y * p.y * sin(TURN * seconds / 5.0) * 0.4;
    } else if (part == 4) {  // puerta
        float angle = -1.35 * max(around(hour, 8.0, 1.2), around(hour, 18.5, 1.2));
        p.xz = spin(p.xz, angle);
        n.xz = spin(n.xz, angle);
    } else if (part == 5) {  // silla: junto al escritorio en horas de trabajo
        float busy = max(around(hour, 11.0, 2.5), around(hour, 21.0, 2.0));
        float angle = mix(0.7, 0.0, busy);
        p.xz = spin(p.xz, angle);
        n.xz = spin(n.xz, angle);
        p += mix(vec3(-1.5, 0.0, 2.6), vec3(0.0, 0.0, -1.0), busy);
    } else if (part == 6) {
        p.xy = spin(p.xy, -TURN * hour / 12.0);
    } else if (part == 7) {
        p.xy = spin(p.xy, -TURN * fract(hour));
    } else if (part == 9) {  // avion de papel
        float angle = TURN * seconds / 10.0;
        p.xy = spin(p.xy, 0.5);
        n.xy = spin(n.xy, 0.5);
        p.xz = spin(p.xz, -angle);
        n.xz = spin(n.xz, -angle);
        p += vec3(6.0 * cos(angle), 3.2 + 1.1 * sin(TURN * seconds / 8.0), 5.0 * sin(angle));
    } else if (part >= 20) {  // cada dia, un libro mas
        p *= step(float(part - 20) + 0.5, books);
    }
    local = p + pivot;
    place = instanceTransform[3].xyz + local;
    normal = n;
    tint = vertexColor.rgb;
    gl_Position = mvp * vec4(place, 1.0);
}

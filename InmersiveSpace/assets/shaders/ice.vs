#version 330

// Bloques de terreno (cloud = 0) y nubes congeladas (cloud = 1).
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;

uniform mat4 mvp;
uniform int cloud;
uniform vec3 anchor;        // esquina comun a todos los bloques
uniform vec3 chunkOffset;   // multiplo exacto del tamano de un bloque
uniform vec2 groundOrigin;
uniform vec3 cloudCenter;
uniform vec3 cloudSize;
uniform vec2 cloudTurn;     // coseno y seno

out vec3 place;
out vec3 pattern;  // coordenadas fijas para el ruido
out vec3 up;
out vec2 hollow;

vec3 turned(vec3 v) { return vec3(v.x * cloudTurn.x + v.z * cloudTurn.y, v.y, v.z * cloudTurn.x - v.x * cloudTurn.y); }

void main() {
    hollow = vertexTexCoord;
    if (cloud == 1) {
        place = cloudCenter + turned(vertexPosition * cloudSize);
        pattern = vertexPosition * cloudSize + 400.0;
        up = turned(normalize(vertexNormal / cloudSize));
        gl_Position = mvp * vec4(place, 1.0);
        return;
    }
    vec3 p = vertexPosition + chunkOffset;
    place = anchor + p;
    pattern = vec3(p.x + groundOrigin.x, p.y, p.z + groundOrigin.y);
    up = vertexNormal;
    gl_Position = mvp * vec4(p, 1.0);
}

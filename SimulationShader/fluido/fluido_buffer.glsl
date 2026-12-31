// Simulacion del fluido: xy = velocidad, z = presion
#iChannel0 "self"

vec4 leer(vec2 p){ return texture(iChannel0, fract(p/iResolution.xy)); }

float rotacional(vec2 p){
    return .5*(leer(p+vec2(1,0)).y - leer(p-vec2(1,0)).y
             - leer(p+vec2(0,1)).x + leer(p-vec2(0,1)).x);
}

// empujon suave en forma de remolino alrededor de c
vec2 remolino(vec2 p, vec2 c, float radio, float giro){
    vec2 d = (p - c)/radio;
    return giro*vec2(-d.y, d.x)*exp(-dot(d, d));
}

void mainImage(out vec4 fragColor, in vec2 fragCoord){
    vec2 R = iResolution.xy;

    // 1. adveccion: traer lo que habia "atras" segun la velocidad
    vec2 p = fragCoord - leer(fragCoord).xy*4.;
    vec4 c = leer(p);
    vec4 e = leer(p+vec2(1,0)), o = leer(p-vec2(1,0));
    vec4 n = leer(p+vec2(0,1)), s = leer(p-vec2(0,1));
    vec4 media = .25*(e + o + n + s);

    // 2. presion: evita que el fluido se amontone
    float divergencia = .5*(e.x - o.x + n.y - s.y);
    float presion = media.z - .25*divergencia;
    vec2 v = mix(c.xy, media.xy, .1) - .25*vec2(e.z - o.z, n.z - s.z);

    // 3. refuerzo de vorticidad: mantiene vivos los remolinos
    vec2 g = vec2(abs(rotacional(p+vec2(1,0))) - abs(rotacional(p-vec2(1,0))),
                  abs(rotacional(p+vec2(0,1))) - abs(rotacional(p-vec2(0,1))));
    v += .12*rotacional(p)*vec2(g.y, -g.x)/(length(g) + 1e-4);

    // 4. agitadores automaticos y mouse
    for(int i = 0; i < 4; i++){
        float k = float(i);
        vec2 centro = R*(.5 + .32*vec2(cos(iTime*.3 + k*1.7), sin(iTime*.23 + k*2.4)));
        v += .02*remolino(fragCoord, centro, .1*R.y, mod(k, 2.)*2. - 1.);
    }
    if(iMouse.z > 0.) v += .15*remolino(fragCoord, iMouse.xy, .07*R.y, 1.);

    v *= .997;
    v /= max(1., length(v)/.7);   // limite de velocidad

    // estado inicial: remolinos repartidos
    if(iFrame < 3){
        v = vec2(0);
        presion = 0.;
        for(int i = 0; i < 12; i++){
            float k = float(i);
            vec2 centro = R*fract(vec2(.13 + k*.618, .37 + k*.414));
            v += .6*remolino(fragCoord, centro, .12*R.y, mod(k, 2.)*2. - 1.);
        }
    }

    fragColor = vec4(v, presion, 1.);
}
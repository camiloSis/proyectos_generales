// Teseracto (hipercubo 4D) giratorio
// Arrastra el mouse para girarlo en 3D.

#define PI 3.1415926538

// rota dos componentes un angulo t
vec2 girar(vec2 p, float t){
    return vec2(p.x*cos(t) - p.y*sin(t), p.x*sin(t) + p.y*cos(t));
}

// distancia de un pixel p al segmento ab; h = posicion sobre el segmento (0 a 1)
float segmento(vec2 p, vec2 a, vec2 b, out float h){
    vec2 pa = p - a, ba = b - a;
    h = clamp(dot(pa, ba)/max(dot(ba, ba), 1e-6), 0., 1.);
    return length(pa - ba*h);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord){
    vec2 uv = (fragCoord - .5*iResolution.xy)/iResolution.y;

    float giroY = iTime*.2, giroX = .4;
    if(iMouse.x > 0.){
        giroY = (iMouse.x/iResolution.x - .5)*2.*PI;
        giroX = (iMouse.y/iResolution.y - .5)*PI;
    }

    vec2  P[16];   // vertices ya proyectados en pantalla
    float W[16];   // su profundidad en la 4a dimension (para el color)

    // --- 1. crear, rotar y proyectar los 16 vertices ---
    for(int i = 0; i < 16; i++){
        float n = float(i);
        vec4 v = vec4(mod(n, 2.),
                      mod(floor(n/2.), 2.),
                      mod(floor(n/4.), 2.),
                      floor(n/8.))*2. - 1.;

        // rotaciones en 4D (las que involucran w)
        v.xw = girar(v.xw, iTime*.5);
        v.zw = girar(v.zw, iTime*.25);
        W[i] = v.w;

        // proyeccion 4D -> 3D (lo mas lejano en w se ve mas pequeno)
        vec3 q = v.xyz * (2./(3. - v.w));

        // rotacion normal en 3D
        q.xz = girar(q.xz, giroY);
        q.yz = girar(q.yz, giroX);

        // proyeccion 3D -> 2D
        P[i] = q.xy * (1.25/(5. - q.z));
    }

    vec3 col = vec3(.01, .01, .03);

    // --- 2. dibujar las 32 aristas ---
    for(int i = 0; i < 16; i++){
        int paso = 1;
        for(int eje = 0; eje < 4; eje++){
            // solo desde el extremo "bajo", para no repetir aristas
            if(mod(float(i/paso), 2.) < .5){
                int j = i + paso;
                float h;
                float d = segmento(uv, P[i], P[j], h);
                float w = mix(W[i], W[j], h);
                vec3 tono = mix(vec3(.1, .7, 1.), vec3(1., .25, .7),
                                clamp(w*.5 + .5, 0., 1.));
                col += tono*(smoothstep(.004, .001, d) + .0015/(d + .006)*.6);
            }
            paso *= 2;
        }
    }

    // --- 3. vertices ---
    for(int i = 0; i < 16; i++){
        col += vec3(1.)*smoothstep(.011, .007, length(uv - P[i]));
    }

    fragColor = vec4(col, 1.);
}
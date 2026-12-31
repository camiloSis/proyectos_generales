// Agujero de gusano largo (basado en https://arxiv.org/abs/1502.03809)

#iChannel0 "file://vialactea.jpg"
#iChannel1 "file://andromeda.jpg"

// Controles deslizantes en la vista previa
#iUniform float largo = 10.0 in {1.0, 40.0}    // mitad del largo de la garganta
#iUniform float suavidad = 0.1 in {0.02, 1.0}  // apertura de las bocas

#define PI 3.1415926538

const int   PASOS = 1000;
const float zoom  = 1.5;

// radio del agujero en la posicion l
float LtoR(float l){
    float x = max(0., 2.*(abs(l)-largo)/(PI*suavidad));
    return 1. + suavidad*(x*atan(x) - .5*log(1.+x*x));
}

// derivada del radio
float LtoDR(float l){
    float x = max(0., 2.*(abs(l)-largo)/(PI*suavidad));
    return 2.*atan(x)*sign(l)/PI;
}

// direccion 3D -> coordenadas de un panorama
vec2 dirAUV(vec3 d){
    float u = .5 - atan(d.z, d.x)/(2.*PI);
    float v = .5 + asin(clamp(d.y, -1., 1.))/PI;
    return vec2(u, v);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord){
    // la camara viaja de un universo al otro
    float camL = cos(iTime*.2)*(largo + 5.);

    vec2 uv = (2.*fragCoord - iResolution.xy)/iResolution.x;
    vec3 vel = normalize(vec3(-zoom, uv));

    // --- girar la camara arrastrando el mouse ---
    if(iMouse.x > 0.){
        float giro = (iMouse.x/iResolution.x - .5)*2.*PI;   // izquierda / derecha
        float incl = (iMouse.y/iResolution.y - .5)*PI;      // arriba / abajo
        vel.xz = vec2( vel.x*cos(incl) + vel.z*sin(incl),
                      -vel.x*sin(incl) + vel.z*cos(incl));
        vel.xy = vec2( vel.x*cos(giro) + vel.y*sin(giro),
                      -vel.x*sin(giro) + vel.y*cos(giro));
    }
    vec2 beta = normalize(vel.yz);

    float l   = camL;
    float dl  = vel.x;
    float H   = LtoR(camL)*length(vel.yz);   // momento angular (se conserva)
    float phi = 0.;
    float limite = max(abs(camL), largo) + 15.;
    bool  salio = false;

    for(int i = 0; i < PASOS; i++){
        if(abs(l) > limite){ salio = true; break; }

        // paso adaptable: enorme dentro del tubo (es recto), fino en las bocas
        float fuera = abs(l) - largo;
        float dt = fuera < 0. ? max(.02, -fuera)
                              : clamp(.08*fuera, .02, 1.);

        float r = LtoR(l);
        dl  += H*H*LtoDR(l)/(r*r*r)*dt;
        l   += dl*dt;
        phi += H/(r*r)*dt;
    }

    // direccion final del rayo en el cielo
    float r  = LtoR(l);
    float dr = LtoDR(l);
    float dx = dl*dr*cos(phi) - H/r*sin(phi);
    float dy = dl*dr*sin(phi) + H/r*cos(phi);
    vec3 v = normalize(vec3(dx, dy*beta));
    vec2 st = dirAUV(vec3(-v.x, v.z, -v.y));

    vec4 cielo = l > 0. ? textureLod(iChannel0, st, 0.)
                        : textureLod(iChannel1, st, 0.);

    // los rayos que nunca salen quedan en negro
    fragColor = salio ? cielo : vec4(0., 0., 0., 1.);
}
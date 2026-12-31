// Mandelbulb animado: fractal 3D con ray marching
// Arrastra el mouse para girar la camara.

const int   ITERACIONES = 8;      // detalle del fractal
const int   PASOS       = 128;    // pasos maximos del rayo
const float DIST_MAX    = 6.0;    // distancia a la que el rayo se rinde

// Paleta de colores suave (t puede ser cualquier numero)
vec3 paleta(float t){
    return 0.5 + 0.5*cos(6.28318*(t + vec3(0.0, 0.15, 0.35)));
}

// Distancia aproximada desde p hasta el fractal.
// "trampa" guarda lo mas cerca que paso la orbita del origen (para el color).
float mapa(vec3 p, out float trampa){
    float n  = 7.0 + 2.0*sin(iTime*0.25);   // exponente animado: entre 5 y 9
    vec3  z  = p;
    float dr = 1.0;                         // derivada, para estimar la distancia
    float r  = length(z);
    trampa   = r;

    for(int i = 0; i < ITERACIONES; i++){
        if(r > 2.0) break;                  // el punto escapo

        // z^n en coordenadas esfericas: el radio se eleva, los angulos se multiplican
        float theta = acos(clamp(z.z/max(r, 1e-6), -1.0, 1.0))*n;
        float phi   = atan(z.y, z.x + 1e-9)*n;
        dr = n*pow(r, n - 1.0)*dr + 1.0;
        z  = pow(r, n)*vec3(sin(theta)*cos(phi), sin(theta)*sin(phi), cos(theta)) + p;

        r = length(z);
        trampa = min(trampa, r);
    }
    return 0.5*log(max(r, 1e-6))*r/dr;
}

// Normal: hacia donde crece la distancia
vec3 normalEn(vec3 p){
    vec2 e = vec2(0.0008, 0.0);
    float t;
    return normalize(vec3(
        mapa(p + e.xyy, t) - mapa(p - e.xyy, t),
        mapa(p + e.yxy, t) - mapa(p - e.yxy, t),
        mapa(p + e.yyx, t) - mapa(p - e.yyx, t)));
}

void mainImage(out vec4 fragColor, in vec2 fragCoord){
    vec2 uv = (fragCoord - 0.5*iResolution.xy)/iResolution.y;

    // --- Camara: gira sola, y el mouse la mueve ---
    float pan  = iTime*0.15;
    float tilt = 0.5;
    if(iMouse.x > 0.0){
        pan += (iMouse.x/iResolution.x - 0.5)*6.28318;
        tilt = (iMouse.y/iResolution.y - 0.5)*2.8;
    }
    vec3 camara  = 2.6*vec3(cos(tilt)*cos(pan), cos(tilt)*sin(pan), sin(tilt));
    vec3 frente  = normalize(-camara);
    vec3 derecha = normalize(cross(frente, vec3(0.0, 0.0, 1.0)));
    vec3 arriba  = cross(derecha, frente);
    vec3 rayo    = normalize(1.5*frente + uv.x*derecha + uv.y*arriba);

    // --- Ray marching: avanza tanto como la distancia al fractal ---
    float dist = 0.0, trampa = 0.0, brillo = 0.0;
    bool  choco = false;
    for(int i = 0; i < PASOS; i++){
        float d = mapa(camara + rayo*dist, trampa);
        brillo += exp(-d*14.0)*0.02;        // halo: suma mas si pasa cerca
        if(d < 0.0006*dist){ choco = true; break; }
        dist += d;
        if(dist > DIST_MAX) break;
    }

    // --- Color ---
    vec3 col = vec3(0.02, 0.02, 0.05)*(1.0 - 0.5*length(uv));   // fondo
    if(choco){
        vec3 p = camara + rayo*dist;
        vec3 n = normalEn(p);
        vec3 luz = normalize(camara + 1.5*derecha + 2.0*arriba);

        float difusa    = max(dot(n, luz), 0.0);
        float especular = pow(max(dot(reflect(-luz, n), -rayo), 0.0), 24.0);
        float borde     = pow(1.0 - max(dot(n, -rayo), 0.0), 3.0);
        float hueco     = clamp(trampa*1.3, 0.15, 1.0);  // oscurece las grietas

        col  = paleta(trampa*1.2 + iTime*0.03)*(0.25 + 0.9*difusa)*hueco;
        col += 0.35*especular + 0.25*borde*vec3(0.4, 0.6, 1.0);
    } else {
        col += min(brillo, 1.0)*vec3(0.25, 0.4, 0.9);
    }

    fragColor = vec4(pow(col, vec3(0.4545)), 1.0);   // correccion gamma
}
// Núcleo físico del visor: métrica de Kerr-Newman, cámara e integrador de rayos de luz.
//
// Unidades G = c = 1 y masa M = 1: las distancias se miden en masas (el horizonte de un agujero
// sin giro está en r = 2). Coordenadas de Kerr-Schild (t, x, y, z), con el giro hacia +z. Se usan
// estas y no las de Boyer-Lindquist porque no fallan en el horizonte ni en el eje.
//
// Este archivo lo comparten el prototipo y el programa: no declara uniforms ni entradas.

struct Agujero {
    float giro;   // a, de 0 (Schwarzschild) a 1 (extremo); con más no hay horizonte
    float carga;  // Q
};

// La métrica es la plana más un término: g = eta + f K K, con K = (1, k).
struct Campo {
    float r;  // radio de Kerr-Schild: constante sobre elipsoides, no sobre esferas. Puede ser < 0
    float f;  // cuánto se aparta del espacio plano
    vec3 k;   // vector unitario; k.z es cos(theta)
    float sigma;  // r^2 + a^2 cos^2(theta): solo es 0 en el anillo
};

// Un rayo de luz: dónde está y su momento p_mu. La componente p_t no cambia en todo el camino,
// porque la métrica no depende del tiempo.
struct Rayo {
    vec3 x;
    vec3 p;
    float pt;
    float lado;  // signo de r: 1 en nuestro lado; -1 tras atravesar el anillo
};

const int CAPTURADO = 0;
const int ESCAPA = 1;
const int SIN_PASOS = 2;
const int ANILLO = 3;  // demasiado cerca de la singularidad para seguir

// Tope fijo del bucle: la extensión Shader Toy compila este archivo con reglas antiguas de GLSL,
// que no admiten un bucle hasta una variable. El límite real lo pone quien llama a trazar.
const int TOPE_PASOS = 10000;

// Cuántos cruces del plano ecuatorial se guardan. Cada vuelta de más da una imagen mucho más fina.
const int CRUCES = 4;
const float CERCA_DEL_ANILLO = 0.001;

struct Resultado {
    int estado;
    Rayo rayo;       // donde terminó
    vec3 direccion;  // hacia dónde iba: si escapa, el punto del cielo que se ve
    int pasos;
    int cruces;
    vec2 cruce[CRUCES];  // puntos (x, y) del plano z = 0, del más cercano a la cámara al más lejano
};

// |r|: dada la posición hay dos soluciones, r y -r. Cuál es la dice el lado del rayo.
float radioKerr(Agujero agujero, vec3 x) {
    float a2 = agujero.giro * agujero.giro;
    float rho2 = dot(x, x) - a2;
    float raiz = sqrt(rho2 * rho2 + 4.0 * a2 * x.z * x.z);
    // Con rho2 < 0, rho2 + raiz resta dos números casi iguales y en 32 bits se pierden las
    // cifras. La segunda forma es la misma cuenta multiplicada por el conjugado.
    float r2 = rho2 > 0.0 ? 0.5 * (rho2 + raiz) : 2.0 * a2 * x.z * x.z / max(raiz - rho2, 1e-12);
    return sqrt(r2);
}

// La singularidad es un anillo de radio a en z = 0, y el círculo que encierra es una puerta: al
// cruzarlo no se sale por debajo, sino a otra región con r < 0. Este es el lado que tiene x
// yendo en línea recta desde un punto cuyo lado se conoce.
// Con horizonte no importa: los rayos se cortan antes de llegar.
float ladoEn(Agujero agujero, vec3 desde, float lado, vec3 x) {
    if (desde.z * x.z >= 0.0) return lado;
    vec2 corte = mix(desde.xy, x.xy, desde.z / (desde.z - x.z));
    return dot(corte, corte) < agujero.giro * agujero.giro ? -lado : lado;
}

Campo campoKerr(Agujero agujero, vec3 x, float lado) {
    float a = agujero.giro, a2 = a * a;
    float r = max(radioKerr(agujero, x), 1e-4), r2 = r * r;
    // k.z = cos(theta) = z / r. Junto al círculo interior los dos tienden a 0 y el cociente
    // pierde las cifras; ahí se despeja de x^2 + y^2 = (r^2 + a^2) sin^2(theta).
    float coseno = r > 0.1 ? x.z / r : (x.z < 0.0 ? -1.0 : 1.0) * sqrt(max(1.0 - dot(x.xy, x.xy) / (r2 + a2), 0.0));
    Campo c;
    c.r = lado * r;
    c.k = vec3((c.r * x.x + a * x.y) / (r2 + a2), (c.r * x.y - a * x.x) / (r2 + a2), lado * coseno);
    // r^2 (2r - Q^2) / (r^4 + a^2 z^2), dividido arriba y abajo por r^2.
    c.sigma = max(r2 + a2 * coseno * coseno, 1e-8);
    c.f = (2.0 * c.r - agujero.carga * agujero.carga) / c.sigma;
    return c;
}

// r+, donde ya nada sale. Si no hay horizonte devuelve 0.
float radioHorizonte(Agujero agujero) {
    float d = 1.0 - agujero.giro * agujero.giro - agujero.carga * agujero.carga;
    return d < 0.0 ? 0.0 : 1.0 + sqrt(d);
}

// Radio de la órbita circular de la luz más interna, la que gira a favor del agujero. Más adentro no
// hay ninguna órbita de luz, así que un rayo que va hacia el centro ya no puede volver.
// Solo vale con horizonte. Es la raíz de r^2 - 3 r + 2 Q^2 + 2 a sqrt(r - Q^2).
float radioSinRetorno(Agujero agujero) {
    float q2 = agujero.carga * agujero.carga;
    float dentro = radioHorizonte(agujero), fuera = 3.0;
    // Bisección, que se queda con el extremo de dentro: pasarse capturaría rayos que sí escapan.
    for (int i = 0; i < 16; i++) {
        float r = 0.5 * (dentro + fuera);
        if (r * r - 3.0 * r + 2.0 * q2 + 2.0 * agujero.giro * sqrt(max(r - q2, 0.0)) < 0.0) dentro = r;
        else fuera = r;
    }
    return dentro;
}

// H = (-p_t^2 + |p|^2 - f s^2) / 2. Para la luz vale 0: lo que se aparte es error del integrador.
float hamiltoniano(Agujero agujero, Rayo rayo) {
    Campo c = campoKerr(agujero, rayo.x, rayo.lado);
    float s = dot(c.k, rayo.p) - rayo.pt;
    return 0.5 * (dot(rayo.p, rayo.p) - rayo.pt * rayo.pt - c.f * s * s);
}

float distanciaAlAnillo(Agujero agujero, vec3 x) {
    return length(vec2(length(x.xy) - agujero.giro, x.z));
}

// Ecuaciones de Hamilton: dx = dH/dp, dp = -dH/dx, en un punto donde el campo es c.
void derivar(Agujero agujero, Campo c, vec3 x, vec3 p, float pt, out vec3 dx, out vec3 dp) {
    float a = agujero.giro, a2 = a * a, coseno = c.k.z, d = c.r * c.r + a2;
    float s = dot(c.k, p) - pt;
    dx = p - c.f * s * c.k;

    // Lo único de H que depende de la posición es f s^2, así que dp = grad(f s^2) / 2. Se deriva a
    // mano: aproximarlo con diferencias costaba seis campos más por punto y era menos preciso.
    vec3 gradR = (c.r * x + vec3(0.0, 0.0, a2 * coseno)) / c.sigma;
    // Sale de cos(theta) = z / r simplificando hasta que no queda ninguna división entre r, que
    // vale 0 al cruzar el anillo.
    vec3 gradCoseno = vec3(-coseno * x.xy, c.r * (1.0 - coseno * coseno)) / c.sigma;
    vec3 gradF = (2.0 * gradR - 2.0 * c.f * (c.r * gradR + a2 * coseno * gradCoseno)) / c.sigma;
    vec3 gradS = (dot(x.xy, p.xy) - 2.0 * c.r * dot(c.k.xy, p.xy)) / d * gradR + p.z * gradCoseno;
    gradS.xy += vec2(c.r * p.x - a * p.y, c.r * p.y + a * p.x) / d;
    dp = s * (0.5 * s * gradF + c.f * gradS);
}

// L_z: se conserva, porque nada cambia al girar alrededor del eje.
float momentoAngular(Rayo rayo) {
    return rayo.x.x * rayo.p.y - rayo.x.y * rayo.p.x;
}

// Rayo que llega a una cámara en x desde la dirección unitaria d. Se traza hacia el pasado: de la
// cámara hacia atrás, para seguir solo la luz que se ve.
// La cámara es un observador euleriano, que existe también en la ergosfera, donde nadie puede
// quedarse quieto. No vale v = (1, d): en espacio curvo ese vector no es de luz.
Rayo rayoDeCamara(Agujero agujero, vec3 x, vec3 d) {
    Campo c = campoKerr(agujero, x, 1.0);
    float w = sqrt(1.0 + c.f);
    vec3 n = d - (1.0 - 1.0 / w) * dot(c.k, d) * c.k;  // d, unitaria según la métrica
    float vt = -w;                                     // v = (0, n) - u, con u la cámara
    vec3 v = n + c.f / w * c.k;
    // Bajar el índice: p = g v = eta v + f (K v) K.
    float kv = vt + dot(c.k, v);
    Rayo rayo;
    rayo.x = x;
    rayo.lado = 1.0;
    rayo.pt = -vt + c.f * kv;
    rayo.p = v + c.f * kv * c.k;
    // Sin normalizar p: su tamaño lleva el corrimiento al rojo.
    return rayo;
}

// Lo mismo en un punto cercano al rayo, que quizá esté al otro lado del círculo interior.
void derivarCerca(Agujero agujero, Rayo rayo, vec3 x, vec3 p, out vec3 dx, out vec3 dp) {
    derivar(agujero, campoKerr(agujero, x, ladoEn(agujero, rayo.x, rayo.lado, x)), x, p, rayo.pt, dx, dp);
}

// Runge-Kutta de cuarto orden. Euler, con el mismo paso, erraba el tamaño de la sombra un 4 %.
// dx1 y dp1: la pendiente al empezar. dxFinal: la velocidad al terminar, aproximada.
void avanzar(Agujero agujero, inout Rayo rayo, float h, vec3 dx1, vec3 dp1, out vec3 dxFinal) {
    // Se suma sobre la marcha en vez de guardar las cuatro pendientes: con menos valores vivos a la
    // vez, la tarjeta puede procesar más píxeles juntos.
    vec3 dx, dp, sumaX = dx1, sumaP = dp1;
    derivarCerca(agujero, rayo, rayo.x + 0.5 * h * dx1, rayo.p + 0.5 * h * dp1, dx, dp);
    sumaX += 2.0 * dx;
    sumaP += 2.0 * dp;
    derivarCerca(agujero, rayo, rayo.x + 0.5 * h * dx, rayo.p + 0.5 * h * dp, dx, dp);
    sumaX += 2.0 * dx;
    sumaP += 2.0 * dp;
    derivarCerca(agujero, rayo, rayo.x + h * dx, rayo.p + h * dp, dx, dp);
    vec3 x = rayo.x + h / 6.0 * (sumaX + dx);
    rayo.p += h / 6.0 * (sumaP + dp);
    rayo.lado = ladoEn(agujero, rayo.x, rayo.lado, x);
    rayo.x = x;
    dxFinal = dx;
}

// Punto donde un paso de x0 a x1 cruza z = 0. Los pasos lejanos son largos y el rayo se curva: en
// vez de una recta se usa la cúbica que respeta posición y velocidad en los dos extremos.
vec2 cruceDelPlano(vec3 x0, vec3 v0, vec3 x1, vec3 v1) {
    vec3 c2 = 3.0 * (x1 - x0) - 2.0 * v0 - v1, c3 = 2.0 * (x0 - x1) + v0 + v1;
    float t = x0.z / (x0.z - x1.z);
    for (int i = 0; i < 3; i++) {  // Newton
        float z = x0.z + t * (v0.z + t * (c2.z + t * c3.z)), dz = v0.z + t * (2.0 * c2.z + 3.0 * t * c3.z);
        if (abs(dz) > 1e-9) t = clamp(t - z / dz, 0.0, 1.0);
    }
    return (x0 + t * (v0 + t * (c2 + t * c3))).xy;
}

// h0: tamaño relativo del paso (0.2 normal, 0.1 alta calidad).
// El resultado sale por parámetro: la extensión no deja devolver estructuras con arreglos.
void trazar(Agujero agujero, Rayo rayo, float h0, int pasosMaximos, out Resultado res) {
    float horizonte = radioHorizonte(agujero);
    float sinRetorno = horizonte > 0.0 ? radioSinRetorno(agujero) : 0.0;
    float limite = max(40.0, 2.0 * length(rayo.x));
    res.estado = SIN_PASOS;
    res.pasos = pasosMaximos;
    res.cruces = 0;
    for (int j = 0; j < CRUCES; j++) res.cruce[j] = vec2(0.0);
    vec3 dx = vec3(0.0), dp;
    for (int i = 0; i < TOPE_PASOS; i++) {
        if (i >= pasosMaximos) break;
        Campo c = campoKerr(agujero, rayo.x, rayo.lado);
        float r = abs(c.r), libre;
        if (horizonte > 0.0) {
            // Hacia el pasado un rayo se pega al horizonte sin cruzarlo: hay que cortarlo ahí.
            if (r < 1.01 * horizonte) {
                res.estado = CAPTURADO;
                res.pasos = i;
                break;
            }
            // Pasos largos lejos y cortos junto al horizonte, donde la luz se curva más.
            libre = max(r - 0.9 * horizonte, 0.05);
        } else {
            // Sin horizonte lo peligroso es el anillo, no el centro.
            libre = distanciaAlAnillo(agujero, rayo.x);
            if (libre < CERCA_DEL_ANILLO) {
                res.estado = ANILLO;
                res.pasos = i;
                break;
            }
            // Delta sería 0 en un horizonte. Si el giro pasa poco de 1 casi lo hay cerca de r = 1:
            // la luz se frena, da vueltas y exige pasos más cortos.
            float r2a2 = r * r + agujero.giro * agujero.giro;
            float delta = r2a2 - 2.0 * c.r + agujero.carga * agujero.carga;
            libre *= min(delta / r2a2, 1.0);
        }
        derivar(agujero, c, rayo.x, rayo.p, rayo.pt, dx, dp);
        // El vector apunta hacia donde crece r. Cortar aquí, y no junto al horizonte, evita la zona
        // donde p se dispara: algún paso demasiado largo rebotaba y dejaba puntos claros en la sombra.
        if (r < sinRetorno && dot(c.r * rayo.x + vec3(0.0, 0.0, agujero.giro * agujero.giro * c.k.z), dx) < 0.0) {
            res.estado = CAPTURADO;
            res.pasos = i;
            break;
        }
        if (r > limite && dot(rayo.x, dx) > 0.0) {
            res.estado = ESCAPA;
            res.pasos = i;
            break;
        }
        float h = h0 * libre / length(dx);
        vec3 antes = rayo.x, dxFinal;
        avanzar(agujero, rayo, h, dx, dp, dxFinal);
        // Solo interesa el plano por fuera del anillo y en nuestro lado: ahí está el disco.
        if (antes.z * rayo.x.z < 0.0 && rayo.lado > 0.0 && res.cruces < CRUCES) {
            vec2 punto = cruceDelPlano(antes, h * dx, rayo.x, h * dxFinal);
            // Las reglas antiguas de GLSL solo dejan indexar con el contador de un bucle.
            for (int j = 0; j < CRUCES; j++) {
                if (j == res.cruces) res.cruce[j] = punto;
            }
            res.cruces++;
        }
    }
    res.rayo = rayo;
    // El parámetro ya avanza hacia el pasado, de la cámara al cielo: no hay que invertir dx.
    res.direccion = normalize(dx);
}

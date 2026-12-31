#pragma once

#include "raylib.h"

// Agujero negro con rotación (métrica de Kerr). Longitudes en radios de Schwarzschild (2M);
// spin: de 0 a 0,99. "up" es el coseno del ángulo con el eje de giro.
// Con spin 0 todo coincide con el agujero sin rotación.
namespace kerr {

inline constexpr float kMaxSpin = 0.99f;

float horizon(float spin);       // coordenada r del horizonte
float innerHorizon(float spin);  // y la del interior
float innerStableOrbit(float spin);  // última órbita circular estable, a favor del giro

// Distancia al centro del horizonte en esa dirección: está achatado.
float horizonAlong(float spin, float up);

// Velocidad angular de una órbita circular del disco; debe coincidir con kerr.fs.
// Sin giro es la de Paczyński-Wiita, como en el resto del juego.
float orbitRate(float spin, float r);

// Lo que necesita kerr.fs para convertir una mirada n en el momento covariante (x, y, z, t)
// del rayo: time + n.x * axis[0] + n.y * axis[1] + n.z * axis[2].
struct Observer {
    Vector4 time;
    Vector4 axis[3];
};
// position: respecto al centro, con el eje de giro en z. stillness: 1 quieto respecto al
// espacio que gira, 0 en caída libre desde el infinito.
Observer observerAt(float spin, Vector3 position, float stillness);

// Arrastre del espacio. Aquí, al revés que arriba, las longitudes y los tiempos van en M (medio
// radio de Schwarzschild). cosine: el del ángulo polar.
float ergosphere(float spin, float cosine);  // coordenada r de su borde
float dragRate(float spin, float r, float cosine);

struct Drag {
    double r = 0.0, cosine = 0.0;
    double horizon = 2.0, ergosphere = 2.0;  // coordenada r de cada uno en esa dirección
    double omega = 0.0;  // giro del espacio, visto desde las estrellas lejanas
    double least = 0.0;  // giro mínimo posible: el de la luz lanzada en contra. Positivo en la ergosfera
    double most = 0.0;
    bool inside() const { return r < ergosphere && r > horizon; }
};
// height: a lo largo del eje; flat: distancia al eje.
Drag dragAt(float spin, float height, float flat);

}  // namespace kerr

#pragma once

#include "raylib.h"

// Agujero negro con rotación (métrica de Kerr). Longitudes en radios de Schwarzschild (2M);
// spin: de 0 a 0,99. "up" es el coseno del ángulo con el eje de giro.
// Con spin 0 todo coincide con el agujero sin rotación.
namespace kerr {

inline constexpr float kMaxSpin = 0.99f;

float horizon(float spin);       // coordenada r del horizonte
float innerStableOrbit(float spin);  // última órbita circular estable, a favor del giro

// Distancia al centro de los dos horizontes en esa dirección: están achatados.
float horizonAlong(float spin, float up);
float innerHorizonAlong(float spin, float up);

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

}  // namespace kerr

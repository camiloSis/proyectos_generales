#pragma once

#include "raylib.h"

// Deformación por marea: la gravedad tira más del lado cercano que del lejano,
// así que alarga los cuerpos hacia el centro y los aprieta a los costados.
namespace tide {

// Cuántas veces más largo queda. closeness: radio de marea / distancia.
float stretch(float closeness, float softness, float limit);

// Alarga en la dirección axis y adelgaza a los lados, sin cambiar el volumen.
Matrix deformation(Vector3 axis, float stretch);

}  // namespace tide

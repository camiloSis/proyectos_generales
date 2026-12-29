#pragma once

#include "raylib.h"

namespace collision {

// Primer contacto de un punto que va de start a end con una esfera.
// Devuelve la fracción del recorrido en [0, 1], o un valor negativo si no la toca.
// Revisar el recorrido evita que los objetos rápidos atraviesen a los pequeños.
float sweepSphere(Vector3 start, Vector3 end, Vector3 center, float radius);

}  // namespace collision

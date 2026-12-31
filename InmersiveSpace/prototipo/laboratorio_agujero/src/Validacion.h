#pragma once

#include "Trazador.h"

// Compara la simulación con soluciones exactas. Devuelve cuántas comprobaciones fallan.
int validar(const Trazador& trazador);

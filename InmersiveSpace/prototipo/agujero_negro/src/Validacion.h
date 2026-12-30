#pragma once

#include "Trazador.h"

// Compara lo que calcula el shader con resultados exactos. Devuelve cuántas fallas hubo.
int validar(const Trazador& trazador);

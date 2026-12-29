#pragma once

#include "raylib.h"

// Ruido de valor en 3D, determinista según la semilla. Resultado en [0, 1].
float valueNoise(Vector3 p, unsigned int seed);

// Suma de octavas de valueNoise, normalizada a [0, 1].
float fractalNoise(Vector3 p, int octaves, unsigned int seed);

float smoothRange(float low, float high, float value);

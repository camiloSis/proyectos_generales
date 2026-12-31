#pragma once

#include "raylib.h"

// Si una esfera puede verse desde esa cámara. aspect: ancho entre alto de la imagen.
bool sphereInView(const Camera3D& view, float aspect, Vector3 center, float radius);

// La proporción de la imagen que se está dibujando.
float currentAspect();

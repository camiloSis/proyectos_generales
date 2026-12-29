#pragma once

#include <string>

#include "raylib.h"

namespace assets {

// Ruta de un recurso, por ejemplo path("shaders/planet.fs").
// Funciona ejecutando desde la raíz del proyecto o desde build/.
std::string path(const std::string& relative);

// Carga shaders/<vertex>.vs (el básico si está vacío) y shaders/<fragment>.fs.
// Si algo falla devuelve el shader por defecto. Admite líneas #include "archivo".
Shader loadShader(const std::string& vertex, const std::string& fragment);

// Carga shaders/<vertex>.vs y shaders/<fragment>.fs. Si falta alguno o no
// compila, el material conserva el shader por defecto y devuelve false.
// El material queda como dueño del shader.
bool loadShader(Material& material, const std::string& vertex, const std::string& fragment);

}  // namespace assets

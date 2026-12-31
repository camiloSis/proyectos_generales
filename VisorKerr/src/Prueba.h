#pragma once
#include <filesystem>

// Compara el borde de la sombra con la teoría usando el shader real. Devuelve cuántas comprobaciones
// fallaron.
int probarSombra(const std::filesystem::path& raiz, float calidad);

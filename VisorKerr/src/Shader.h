#pragma once
#include <epoxy/gl.h>

#include <filesystem>
#include <string>
#include <vector>

#include "Camara.h"

// Programa de la tarjeta gráfica que pinta toda la pantalla con un archivo .frag. GLSL no tiene
// #include, así que se reemplaza aquí antes de compilar.
class Shader {
public:
    // Lanza std::runtime_error, con archivo y línea, si no compila.
    explicit Shader(std::filesystem::path archivo);
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    // Vuelve a leer los archivos. Si fallan lanza el error y sigue sirviendo el programa anterior.
    void recargar();

    void usar() const { glUseProgram(programa_); }
    // Todos requieren haber llamado a usar(). Un nombre que el shader no usa se ignora.
    void poner(const char* nombre, float valor) const { glUniform1f(lugar(nombre), valor); }
    void poner(const char* nombre, int valor) const { glUniform1i(lugar(nombre), valor); }
    void poner(const char* nombre, float x, float y) const { glUniform2f(lugar(nombre), x, y); }
    void poner(const char* nombre, Vec3 v) const { glUniform3f(lugar(nombre), v.x, v.y, v.z); }

private:
    GLint lugar(const char* nombre) const { return glGetUniformLocation(programa_, nombre); }

    std::filesystem::path archivo_;
    GLuint programa_ = 0;
};

#include "Shader.h"

#include <algorithm>
#include <format>
#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace {

// Un solo triángulo que se sale de la pantalla y la cubre entera. Sus vértices salen del número de
// vértice, sin necesidad de guardarlos en memoria.
constexpr const char* kVertices = R"(#version 330 core
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(2.0 * p - 1.0, 0.0, 1.0);
}
)";

using Rutas = std::vector<std::filesystem::path>;

// Agrega a salida el archivo con sus #include resueltos. rutas acumula los archivos leídos: el lugar
// de cada uno es el número con el que el compilador lo nombrará en los errores.
void leer(const std::filesystem::path& archivo, Rutas& rutas, std::string& salida) {
    std::ifstream entrada(archivo);
    if (!entrada) throw std::runtime_error("no se pudo leer " + archivo.string());
    size_t numero = rutas.size();
    rutas.push_back(archivo);

    static const std::regex kInclude(R"(^\s*#include\s+"([^"]+)\".*)");
    std::string linea;
    for (int n = 1; std::getline(entrada, linea); n++) {
        std::smatch partes;
        if (!std::regex_match(linea, partes, kInclude)) {
            salida += linea + '\n';
            continue;
        }
        auto otro = (archivo.parent_path() / partes[1].str()).lexically_normal();
        if (!std::filesystem::exists(otro))
            throw std::runtime_error(std::format("{}:{}: no existe {}", archivo.string(), n, otro.string()));
        // Una sola vez cada archivo: repetirlo daría funciones duplicadas.
        if (std::find(rutas.begin(), rutas.end(), otro) == rutas.end()) {
            salida += std::format("#line 1 {}\n", rutas.size());
            leer(otro, rutas, salida);
        }
        salida += std::format("#line {} {}\n", n + 1, numero);
    }
}

// Los compiladores empiezan cada error con "archivo:línea" (Mesa, AMD) o "archivo(línea)" (NVIDIA),
// con el archivo como número. Se cambia por su ruta.
std::string conRutas(const std::string& mensaje, const Rutas& rutas) {
    static const std::regex kLugar(R"(^(?:ERROR: )?(\d+)[:(](\d+)\)?(?:\((\d+)\))?[ :]*(.*)$)");
    std::istringstream lineas(mensaje);
    std::string linea, salida;
    while (std::getline(lineas, linea)) {
        std::smatch partes;
        if (std::regex_match(linea, partes, kLugar) && std::stoul(partes[1]) < rutas.size())
            linea = std::format("{}:{}{}: {}", rutas[std::stoul(partes[1])].string(), partes[2].str(),
                                partes[3].matched ? ":" + partes[3].str() : "", partes[4].str());
        if (!linea.empty()) salida += linea + '\n';
    }
    return salida;
}

GLuint compilar(GLenum tipo, const std::string& codigo, const Rutas& rutas) {
    GLuint shader = glCreateShader(tipo);
    const char* texto = codigo.c_str();
    glShaderSource(shader, 1, &texto, nullptr);
    glCompileShader(shader);
    GLint bien = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &bien);
    if (bien) return shader;
    GLint largo = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &largo);
    std::string mensaje(std::max(largo, 1), '\0');
    glGetShaderInfoLog(shader, largo, nullptr, mensaje.data());
    glDeleteShader(shader);
    throw std::runtime_error(conRutas(mensaje.c_str(), rutas));
}

}  // namespace

Shader::Shader(std::filesystem::path archivo) : archivo_(std::move(archivo)) { recargar(); }

Shader::~Shader() { glDeleteProgram(programa_); }

void Shader::recargar() {
    Rutas rutas;
    std::string codigo;
    leer(archivo_.lexically_normal(), rutas, codigo);

    GLuint fragmentos = compilar(GL_FRAGMENT_SHADER, codigo, rutas);
    GLuint vertices = compilar(GL_VERTEX_SHADER, kVertices, {});
    GLuint nuevo = glCreateProgram();
    glAttachShader(nuevo, vertices);
    glAttachShader(nuevo, fragmentos);
    glLinkProgram(nuevo);
    glDeleteShader(vertices);
    glDeleteShader(fragmentos);

    GLint bien = 0;
    glGetProgramiv(nuevo, GL_LINK_STATUS, &bien);
    if (!bien) {
        char mensaje[2048] = "";
        glGetProgramInfoLog(nuevo, sizeof mensaje, nullptr, mensaje);
        glDeleteProgram(nuevo);
        throw std::runtime_error(archivo_.string() + ": " + mensaje);
    }
    glDeleteProgram(programa_);
    programa_ = nuevo;
}

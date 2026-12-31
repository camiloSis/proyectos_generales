#include "Parametros.h"

#include <charconv>
#include <format>
#include <fstream>
#include <stdexcept>

namespace {

constexpr Ajuste kAjustes[] = {
    {"giro", &Parametros::giro, 0.0f, 1.3f, "giro a; con más de 1 no hay horizonte", true},
    {"carga", &Parametros::carga, 0.0f, 1.0f, "carga Q; con carga, las órbitas del disco son aproximadas", true},
    {"masa", &Parametros::masa, 1.0f, 1e11f,
     "en masas solares. No cambia la imagen: todo se mide en masas del agujero, así que solo convierte las "
     "distancias a km (1 masa solar = 1.4766 km)", false, Mezcla::Proporcional},
    {"disco_opacidad", &Parametros::discoOpacidad, 0.0f, 1.0f, "0 quita el disco", true},
    {"disco_exterior", &Parametros::discoExterior, 2.0f, 60.0f, "radio del borde exterior", true},
    {"disco_interior_desnuda", &Parametros::discoInteriorDesnuda, 0.5f, 10.0f, "borde interior si no hay horizonte", true},
    {"disco_temperatura", &Parametros::discoTemperatura, 1000.0f, 20000.0f, "la máxima, en kelvin", true},
    {"calidad", &Parametros::calidad, 0.05f, 0.3f, "tamaño del paso: 0.2 normal, 0.1 alta", true, Mezcla::Escalon},
    {"pasos", &Parametros::pasos, 50.0f, 2000.0f, "tope de pasos por rayo", true, Mezcla::Escalon},
    {"escala", &Parametros::escala, 0.25f, 1.0f, "resolución interna de la ventana y de --medir", false, Mezcla::Escalon},
    {"muestras", &Parametros::muestras, 1.0f, 8.0f, "muestras por lado de cada píxel al exportar, para suavizar los bordes: 2 son 4 en total", false, Mezcla::Escalon},
    {"modo", &Parametros::modo, 0.0f, 3.0f, "0 normal, 1 pasos, 2 error de H, 3 cuadrícula", false, Mezcla::Escalon},
    {"distancia", &Parametros::distancia, 0.5f, 500.0f, "de la cámara al centro, en masas", false, Mezcla::Proporcional},
    {"altura", &Parametros::altura, -90.0f, 90.0f, "grados sobre el plano del disco", false},
    {"vuelta", &Parametros::vuelta, -360.0f, 360.0f, "grados alrededor del eje", false, Mezcla::Angulo},
    {"desvio", &Parametros::desvio, -180.0f, 180.0f, "grados que la cámara mira a la derecha del agujero", false, Mezcla::Angulo},
    {"cabeceo", &Parametros::cabeceo, -180.0f, 180.0f, "grados que la cámara mira por encima del agujero", false},
    {"campo", &Parametros::campo, 10.0f, 120.0f, "campo de visión vertical, en grados", false},
};

}  // namespace

std::span<const Ajuste> ajustes() { return kAjustes; }

const Ajuste& ajuste(std::string_view nombre) {
    for (const Ajuste& a : kAjustes)
        if (nombre == a.nombre) return a;
    throw std::runtime_error("no existe el parámetro " + std::string(nombre));
}

float leerNumero(const std::string& nombre, const std::string& texto) {
    float valor = 0.0f;
    // from_chars y no stof: siempre usa punto decimal, sea cual sea el idioma del sistema.
    auto [fin, error] = std::from_chars(texto.data(), texto.data() + texto.size(), valor);
    if (error != std::errc() || fin != texto.data() + texto.size())
        throw std::runtime_error(std::format("{}: \"{}\" no es un número", nombre, texto));
    return valor;
}

void poner(Parametros& parametros, const std::string& nombre, const std::string& texto) {
    const Ajuste& a = ajuste(nombre);
    float valor = leerNumero(nombre, texto);
    // Escrito así para que también rechace nan.
    if (!(valor >= a.minimo && valor <= a.maximo))
        throw std::runtime_error(std::format("{} debe estar entre {} y {}", nombre, a.minimo, a.maximo));
    parametros.*a.valor = valor;
}

void guardarParametros(const Parametros& parametros, const std::filesystem::path& archivo) {
    std::ofstream salida(archivo);
    salida << "# Visor de Kerr\n";
    // format escribe las cifras justas para recuperar el mismo número al leerlo.
    for (const Ajuste& a : kAjustes) salida << std::format("{}={}\n", a.nombre, parametros.*a.valor);
    salida.close();
    if (!salida) throw std::runtime_error("no se pudo escribir " + archivo.string());
}

void leerClaves(const std::filesystem::path& archivo, const std::function<void(const std::string&, const std::string&)>& usar) {
    std::ifstream entrada(archivo);
    if (!entrada) throw std::runtime_error("no se pudo leer " + archivo.string());
    auto sinEspacios = [](const std::string& texto) {
        size_t desde = texto.find_first_not_of(" \t\r"), hasta = texto.find_last_not_of(" \t\r");
        return desde == std::string::npos ? std::string() : texto.substr(desde, hasta - desde + 1);
    };
    std::string linea;
    for (int n = 1; std::getline(entrada, linea); n++) {
        linea = sinEspacios(linea);
        if (linea.empty() || linea[0] == '#') continue;
        try {
            size_t igual = linea.find('=');
            if (igual == std::string::npos) throw std::runtime_error("falta el signo =");
            usar(sinEspacios(linea.substr(0, igual)), sinEspacios(linea.substr(igual + 1)));
        } catch (const std::exception& e) {
            throw std::runtime_error(std::format("{}:{}: {}", archivo.string(), n, e.what()));
        }
    }
    // getline también termina si falla la lectura, por ejemplo de una carpeta.
    if (entrada.bad()) throw std::runtime_error("no se pudo leer " + archivo.string());
}

Parametros cargarParametros(const std::filesystem::path& archivo) {
    Parametros parametros;
    leerClaves(archivo, [&](const std::string& clave, const std::string& valor) { poner(parametros, clave, valor); });
    return parametros;
}

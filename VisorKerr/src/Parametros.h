#pragma once
#include <filesystem>
#include <functional>
#include <span>
#include <string>
#include <string_view>

// Todo lo que se puede ajustar. Los nombres coinciden con los uniforms del shader cuando los hay.
struct Parametros {
    float giro = 0.9f;
    float carga = 0.0f;
    float masa = 4.3e6f;  // en soles, como Sagitario A*. Solo para convertir unidades

    float discoOpacidad = 0.85f;
    float discoExterior = 14.0f;
    float discoInteriorDesnuda = 2.0f;
    float discoTemperatura = 6000.0f;

    float calidad = 0.2f;  // h0: tamaño relativo del paso
    float pasos = 700.0f;  // tope con calidad 0.2; el shader lo sube si hace falta
    float escala = 0.5f;   // tamaño de la imagen interna respecto a la ventana; no afecta a las capturas
    float muestras = 2.0f; // por lado de cada píxel, solo al exportar: 2 son 4 en total
    float modo = 0.0f;

    // Dónde está la cámara, en ángulos alrededor del agujero, y cuánto se aparta su mirada de él.
    float distancia = 30.0f;
    float altura = 10.0f;   // grados sobre el plano del disco
    float vuelta = -90.0f;  // grados alrededor del eje de giro
    float desvio = 0.0f;    // grados hacia la derecha
    float cabeceo = 0.0f;   // grados hacia arriba
    float campo = 45.0f;    // de visión vertical, en grados
};

// Cómo se pasa de un valor a otro en un recorrido de cámara.
enum class Mezcla {
    Continua,
    Proporcional,  // para lo que se mide en órdenes de magnitud: de 10 a 1000 pasa por 100
    Angulo,        // por el lado corto
    Escalon,       // no hay valores intermedios
};

// Descripción de un parámetro. La usan la línea de comandos, los archivos y el panel.
struct Ajuste {
    const char* nombre;
    float Parametros::*valor;
    float minimo, maximo;
    const char* ayuda;
    bool uniforme;  // si se envía tal cual al shader
    Mezcla mezcla = Mezcla::Continua;
};

std::span<const Ajuste> ajustes();
const Ajuste& ajuste(std::string_view nombre);  // std::runtime_error si no existe

// Da el valor a un parámetro por su nombre. Lanza std::runtime_error si no existe, no es un número o
// se sale de sus límites.
void poner(Parametros& parametros, const std::string& nombre, const std::string& texto);

// Las piezas para leer archivos de texto con líneas clave=valor. Las que empiezan con # se ignoran. A
// los errores que lance usar se les agrega el archivo y la línea.
void leerClaves(const std::filesystem::path& archivo, const std::function<void(const std::string& clave, const std::string& valor)>& usar);
float leerNumero(const std::string& nombre, const std::string& texto);

// Archivo con una línea clave=valor por parámetro. Lo que no aparezca queda con su valor inicial.
void guardarParametros(const Parametros& parametros, const std::filesystem::path& archivo);
Parametros cargarParametros(const std::filesystem::path& archivo);

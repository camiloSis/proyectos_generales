#pragma once

#include <string>
#include <vector>

#include "raylib.h"
#include "world/BodyPainter.h"

// Valor con unidad para la ficha. Vacío significa que no hay dato verificado.
struct Quantity {
    bool known = false;
    double value = 0.0;
    std::string unit;
    std::string text;  // listo para mostrar
};

enum class SceneType { Free, BlackHole, Quasar, Pulsar, Star, Nebula, System, Galaxy, Wormhole };

struct PlanetSpec {
    std::string name;
    float radiusKm = 6371.0f;
    float orbitAu = 1.0f;
    float periodDays = 365.0f;
    Surface surface = Surface::Moon;
    bool rings = false;
    float gravity = 1.0f;  // en la superficie, respecto a la Tierra
};

struct CompanionSpec {
    bool present = false;
    std::string name;
    float radius = 50.0f;
    float orbit = 500.0f;
    float period = 300.0f;
    Color color = WHITE;
    float stretch = 1.0f;    // alargada por la marea
    bool losesGas = false;   // el agujero negro le arranca materia
};

// Cómo se construye la escena. Medidas en unidades de juego.
struct SceneSpec {
    SceneType type = SceneType::Free;
    std::string shape;  // variante de nebulosa o galaxia
    float radius = 100.0f;
    float arrival = 800.0f;  // distancia a la que llega la nave
    float spinPeriod = 5.0f;
    Color color = WHITE;
    std::vector<Color> palette;
    float cells = 9.0f;      // celdas en la superficie de la estrella
    float activity = 0.3f;   // manchas y contraste, de 0 a 1
    float field = 0.0f;      // intensidad visible del campo magnético, de 0 a 1
    bool beams = true;       // haces de un púlsar
    bool wind = false;       // ondas de viento de un púlsar joven
    bool disc = false;
    bool jets = false;
    bool lobes = false;
    bool pulsar = false;
    bool bar = false;
    bool satellite = false;
    int stars = 0;
    int arms = 2;
    float gravity = 1.0f;  // en la superficie, respecto al Sol
    float rockTide = 0.0f;  // radio de marea real de una roca, en radios del objeto
    float shipTide = 0.0f;  // el de una nave de 10 m que resiste 10 g
    float discOuter = 0.0f; // en radios; 0 usa el valor de su tipo
    int asteroids = 0;     // en órbita, entre estas dos distancias
    float asteroidsFrom = 0.0f;
    float asteroidsTo = 0.0f;
    float referenceAu = 1.0f;
    float referenceDays = 365.0f;
    CompanionSpec companion;
    std::vector<PlanetSpec> planets;
};

struct Destination {
    std::string name;
    std::string category;
    std::string description;
    std::string note;
    std::vector<std::string> sources;
    Quantity distance;
    Quantity mass;
    Quantity radius;
    bool hypothetical = false;
    SceneSpec scene;
};

// Lee assets/destinos.json. Las entradas con errores se omiten con un aviso.
// Siempre devuelve al menos el espacio profundo, en la primera posición.
std::vector<Destination> loadDestinations(const std::string& path);

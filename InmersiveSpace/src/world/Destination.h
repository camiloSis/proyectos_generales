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

enum class SceneType { Free, BlackHole, Quasar, Pulsar, Star, Nebula, System, Galaxy, Wormhole, Lookout, SaturnWormhole, Gargantua, WaterPlanet, IcePlanet, Tesseract, SpinStation, WhiteHole };

// Los escenarios tienen clase propia (src/scenes); los demás tipos los construye Scene.
inline bool isScenario(SceneType type) {
    return type == SceneType::Lookout || type == SceneType::SaturnWormhole || type == SceneType::Gargantua ||
           type == SceneType::WaterPlanet || type == SceneType::IcePlanet || type == SceneType::Tesseract ||
           type == SceneType::SpinStation || type == SceneType::WhiteHole;
}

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
// Imágenes de assets/textures para el cielo de este universo y del otro.
struct PanoramaSpec {
    std::string home, other;
    std::string antiverse;  // al otro lado del anillo de Gargantúa con rotación
};

// Foto de assets/textures/fotos sobre el cielo. Ángulos en grados; la nave llega mirando a 0, 0.
struct PhotoSpec {
    std::string image;
    float azimuth = 0.0f;    // hacia la derecha
    float elevation = 0.0f;  // hacia arriba
    float size = 15.0f;      // lado mayor
    float roll = 0.0f;
    float brightness = 1.0f;
};

// Cómo se ve el cielo desde un destino.
struct SkySpec {
    Vector3 view{};  // punto del panorama que queda al frente (derecha, arriba) e inclinación, en grados
    Vector3 tint{1.0f, 1.0f, 1.0f};  // incluye el brillo
    std::vector<PhotoSpec> photos;
};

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
    double solarMasses = 0.0;  // de la ficha; 0 si no se conoce
    float spin = -1.0f;    // giro de Gargantúa en modo realista, de 0 a 0,99; negativo: sin rotación (Schwarzschild)
    PanoramaSpec panoramas;
    SkySpec sky;
    CompanionSpec companion;
    std::vector<PlanetSpec> planets;
};

// Qué respalda un destino; lo muestra su ficha.
enum class Evidence { Observed, Theoretical, License };

struct Destination {
    std::string name;
    std::string category;
    std::string description;
    std::string note;
    std::vector<std::string> sources;
    Quantity distance;
    Quantity mass;
    Quantity radius;
    Evidence evidence = Evidence::License;
    SceneSpec scene;
};

// Lee assets/destinos.json. Las entradas con errores se omiten con un aviso.
// Siempre devuelve al menos el espacio profundo, en la primera posición.
std::vector<Destination> loadDestinations(const std::string& path);

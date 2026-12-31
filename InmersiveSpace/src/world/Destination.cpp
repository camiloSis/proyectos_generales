#include "world/Destination.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <nlohmann/json.hpp>

#include "raymath.h"
#include <stdexcept>

namespace {

using nlohmann::json;

// Radio de Schwarzschild por cada masa solar: 2GM/c².
constexpr double kSchwarzschildKm = 2.95325;

// 26000 -> "26 000"; 4.24 -> "4,24".
std::string formatNumber(double value) {
    const bool grouped = std::fabs(value) >= 1000.0;
    std::string text = TextFormat(grouped ? "%.0f" : "%.4g", value);
    std::replace(text.begin(), text.end(), '.', ',');
    if (std::fabs(value) >= 10000.0) {
        for (std::size_t i = text.size(); i > 3; i -= 3) text.insert(i - 3, " ");
    }
    return text;
}

std::string formatQuantity(double value, const std::string& unit) {
    // Escala larga del español: un billón es un millón de millones.
    if (value >= 1e12) return formatNumber(value / 1e12) + " billones de " + unit;
    if (value >= 1e6) return formatNumber(value / 1e6) + " millones de " + unit;
    return formatNumber(value) + " " + unit;
}

Quantity readQuantity(const json& entry, const char* key) {
    Quantity q;
    const auto it = entry.find(key);
    if (it == entry.end() || it->is_null()) return q;
    q.known = true;
    q.value = it->at("valor").get<double>();
    q.unit = it->at("unidad").get<std::string>();
    q.text = it->value("texto", "");
    if (!q.text.empty()) return q;

    const std::string prefix = it->value("prefijo", "≈");
    q.text = (prefix.empty() ? "" : prefix + " ") + formatQuantity(q.value, q.unit);
    const std::string detail = it->value("detalle", "");
    if (!detail.empty()) q.text += " (" + detail + ")";
    return q;
}

Color readColor(const json& value) {
    const auto rgb = value.get<std::vector<int>>();
    if (rgb.size() != 3) throw std::runtime_error("un color necesita 3 valores");
    const auto channel = [](int v) { return static_cast<unsigned char>(std::clamp(v, 0, 255)); };
    return {channel(rgb[0]), channel(rgb[1]), channel(rgb[2]), 255};
}

float readPositive(const json& entry, const char* key, float fallback) {
    const float value = entry.value(key, fallback);
    if (!(value > 0.0f)) throw std::runtime_error(std::string("'") + key + "' debe ser mayor que cero");
    return value;
}

// Como map::at, pero el aviso dice qué valor no se reconoce.
template <typename T>
T lookUp(const std::map<std::string, T>& names, const std::string& key) {
    const auto it = names.find(key);
    if (it == names.end()) throw std::runtime_error("valor desconocido: '" + key + "'");
    return it->second;
}

Surface readSurface(const json& entry) {
    static const std::map<std::string, Surface> names{
        {"oceano", Surface::Ocean},   {"desierto", Surface::Desert},    {"luna", Surface::Moon},
        {"hielo", Surface::Ice},      {"gas_calido", Surface::WarmGas}, {"gas_azul", Surface::BlueGas},
        {"lava", Surface::Lava},      {"venus", Surface::Venus},        {"marte", Surface::Mars},
        {"jupiter", Surface::Jupiter}, {"saturno", Surface::Saturn},    {"urano", Surface::Uranus},
        {"neptuno", Surface::Neptune}};
    return lookUp(names, entry.value("textura", "luna"));
}

SkySpec readSky(const json& entry) {
    SkySpec sky;
    const auto view = entry.value("vista", std::vector<float>{0.0f, 0.0f, 0.0f});
    if (view.size() != 3) throw std::runtime_error("'vista' lleva tres ángulos");
    sky.view = {view[0], view[1], view[2]};
    const float brightness = std::clamp(entry.value("brillo", 1.0f), 0.0f, 2.0f);
    const Color tint = entry.contains("tono") ? readColor(entry["tono"]) : WHITE;
    sky.tint = Vector3{static_cast<float>(tint.r), static_cast<float>(tint.g), static_cast<float>(tint.b)} * (brightness / 255.0f);
    if (!entry.contains("fotos")) return sky;
    for (const json& p : entry["fotos"]) {
        PhotoSpec photo;
        photo.image = p.at("imagen").get<std::string>();
        const auto place = p.at("direccion").get<std::vector<float>>();
        if (place.size() != 2) throw std::runtime_error("'direccion' lleva dos ángulos");
        photo.azimuth = place[0];
        photo.elevation = place[1];
        photo.size = std::min(readPositive(p, "tamano", photo.size), 120.0f);
        photo.roll = p.value("giro", 0.0f);
        photo.brightness = std::clamp(p.value("brillo", 1.0f), 0.0f, 1.0f);
        sky.photos.push_back(photo);
    }
    return sky;
}

SceneSpec readScene(const json& entry) {
    static const std::map<std::string, SceneType> types{
        {"libre", SceneType::Free},       {"agujero_negro", SceneType::BlackHole}, {"cuasar", SceneType::Quasar},
        {"pulsar", SceneType::Pulsar},    {"estrella", SceneType::Star},           {"nebulosa", SceneType::Nebula},
        {"sistema", SceneType::System},   {"galaxia", SceneType::Galaxy},          {"gusano", SceneType::Wormhole},
        {"mirador", SceneType::Lookout}, {"gusano_saturno", SceneType::SaturnWormhole},
        {"gargantua", SceneType::Gargantua}, {"planeta_agua", SceneType::WaterPlanet},
        {"planeta_hielo", SceneType::IcePlanet}, {"teseracto", SceneType::Tesseract},
        {"estacion_giratoria", SceneType::SpinStation}, {"agujero_blanco", SceneType::WhiteHole}};
    SceneSpec scene;
    scene.type = lookUp(types, entry.at("tipo").get<std::string>());
    scene.shape = entry.value("forma", "");
    scene.radius = readPositive(entry, "radio", scene.radius);
    scene.arrival = readPositive(entry, "llegada", scene.radius * 5.0f);
    scene.spinPeriod = readPositive(entry, "periodo", scene.spinPeriod);
    scene.cells = readPositive(entry, "celdas", scene.cells);
    scene.activity = std::clamp(entry.value("actividad", scene.activity), 0.0f, 1.0f);
    scene.field = std::clamp(entry.value("campo", scene.field), 0.0f, 1.0f);
    scene.beams = entry.value("haces", true);
    scene.wind = entry.value("viento", false);
    scene.disc = entry.value("disco", false);
    if (entry.contains("disco_hasta")) scene.discOuter = readPositive(entry, "disco_hasta", 0.0f);
    scene.jets = entry.value("chorros", false);
    scene.lobes = entry.value("lobulos", false);
    scene.pulsar = entry.value("pulsar", false);
    scene.bar = entry.value("barra", false);
    scene.satellite = entry.value("satelite", false);
    scene.stars = std::clamp(entry.value("estrellas", 0), 0, 12);
    scene.arms = std::clamp(entry.value("brazos", 2), 1, 8);
    scene.referenceAu = readPositive(entry, "ua_referencia", scene.referenceAu);
    scene.referenceDays = readPositive(entry, "dias_referencia", scene.referenceDays);
    if (entry.contains("color")) scene.color = readColor(entry["color"]);
    if (entry.contains("colores")) {
        for (const json& color : entry["colores"]) scene.palette.push_back(readColor(color));
    }
    if (scene.palette.empty()) scene.palette.push_back(scene.color);

    if (entry.contains("panoramas")) {
        const json& p = entry["panoramas"];
        scene.panoramas = {p.value("este", ""), p.value("otro", ""), p.value("antiverso", "")};
    }
    if (entry.contains("giro")) scene.spin = std::clamp(entry["giro"].get<float>(), 0.0f, 0.99f);
    if (entry.contains("cielo")) scene.sky = readSky(entry["cielo"]);
    if (entry.contains("companera")) {
        const json& c = entry["companera"];
        scene.companion.present = true;
        scene.companion.name = c.value("nombre", "Compañera");
        scene.companion.radius = readPositive(c, "radio", 50.0f);
        scene.companion.orbit = readPositive(c, "orbita", 500.0f);
        scene.companion.period = readPositive(c, "periodo", 300.0f);
        scene.companion.stretch = std::clamp(c.value("estirada", 1.0f), 1.0f, 2.0f);
        scene.companion.losesGas = c.value("pierde_gas", false);
        if (c.contains("color")) scene.companion.color = readColor(c["color"]);
    }
    if (entry.contains("asteroides")) {
        const json& a = entry["asteroides"];
        scene.asteroids = std::clamp(a.value("cantidad", 60), 0, 200);
        scene.asteroidsFrom = readPositive(a, "desde", scene.radius * 3.0f);
        scene.asteroidsTo = readPositive(a, "hasta", scene.radius * 8.0f);
        if (scene.asteroidsTo < scene.asteroidsFrom) throw std::runtime_error("'hasta' debe ser mayor que 'desde'");
    }
    if (entry.contains("planetas")) {
        for (const json& p : entry["planetas"]) {
            PlanetSpec planet;
            planet.name = p.at("nombre").get<std::string>();
            planet.radiusKm = readPositive(p, "radio_km", planet.radiusKm);
            planet.orbitAu = readPositive(p, "orbita_ua", planet.orbitAu);
            planet.periodDays = readPositive(p, "periodo_dias", planet.periodDays);
            planet.surface = readSurface(p);
            planet.gravity = readPositive(p, "gravedad", planet.gravity);
            planet.rings = p.value("anillos", false);
            scene.planets.push_back(planet);
        }
    }
    return scene;
}

constexpr double kSunKm = 695700.0;

struct Compactness {
    double mass = 1.0;    // en soles
    double radius = 1.0;
};

// Masa y radio del cuerpo central, con valores típicos si la ficha no los trae.
Compactness compactnessOf(const Destination& d) {
    const SceneType type = d.scene.type;
    Compactness body;
    if (type == SceneType::Pulsar) body = {1.4, 10.0 / kSunKm};
    if (d.mass.known && d.mass.unit == "masas solares") body.mass = d.mass.value;
    if (type == SceneType::BlackHole || type == SceneType::Quasar) {
        body.radius = body.mass * kSchwarzschildKm / kSunKm;
    } else if (d.radius.known && d.radius.unit == "radios solares") {
        body.radius = d.radius.value;
    } else if (d.radius.known && d.radius.unit == "km" && type != SceneType::System) {
        body.radius = d.radius.value / kSunKm;  // en un sistema, el radio es el de sus órbitas
    } else if (type != SceneType::Pulsar) {
        body.mass = 1.0;  // sin radio verificado: como el Sol
    }
    return body;
}

void readPhysics(Destination& d) {
    const Compactness body = compactnessOf(d);
    d.scene.gravity = static_cast<float>(body.mass / (body.radius * body.radius));
    // Límite de Roche de una roca de 2000 kg/m³: 1,26 R (densidad / 2000)^(1/3).
    d.scene.rockTide = static_cast<float>(1.12 * std::cbrt(body.mass) / body.radius);
    // Donde 2 G M L / r³ = 10 g, con L = 10 m.
    d.scene.shipTide = static_cast<float>(2.983e6 * std::cbrt(body.mass) / (body.radius * kSunKm * 1000.0));
}

Destination readDestination(const json& entry) {
    Destination d;
    d.name = entry.at("nombre").get<std::string>();
    d.category = entry.at("categoria").get<std::string>();
    d.description = entry.value("descripcion", "");
    d.note = entry.value("nota", "");
    d.sources = entry.value("fuentes", std::vector<std::string>{});
    static const std::map<std::string, Evidence> evidences{
        {"observado", Evidence::Observed}, {"teorico", Evidence::Theoretical}, {"licencia", Evidence::License}};
    d.evidence = lookUp(evidences, entry.at("evidencia").get<std::string>());
    d.distance = readQuantity(entry, "distancia");
    d.mass = readQuantity(entry, "masa");
    d.radius = readQuantity(entry, "radio");
    d.scene = readScene(entry.at("escena"));
    if (d.mass.known && d.mass.unit == "masas solares") d.scene.solarMasses = d.mass.value;

    const bool hole = d.scene.type == SceneType::BlackHole || d.scene.type == SceneType::Quasar;
    if ((hole || d.scene.type == SceneType::Gargantua) && !d.radius.known && d.mass.known) {
        d.radius.known = true;
        d.radius.value = d.mass.value * kSchwarzschildKm;
        d.radius.unit = "km";
        // Tres cifras: la masa tampoco se conoce con más precisión.
        const double step = std::pow(10.0, std::floor(std::log10(d.radius.value)) - 2.0);
        d.radius.text = "≈ " + formatQuantity(std::round(d.radius.value / step) * step, "km") + " (calculado)";
    }
    readPhysics(d);
    const auto remark = [&](const char* text) { d.note += (d.note.empty() ? "" : " ") + std::string(text); };
    const bool massive = hole || d.scene.type == SceneType::Star || d.scene.type == SceneType::System ||
                         d.scene.type == SceneType::Pulsar || d.scene.pulsar;
    if (hole) remark("La luz se curva según la relatividad general; el color del disco es ilustrativo.");
    if (hole) remark("Salir del horizonte es una licencia de juego.");
    if (hole && d.scene.rockTide > 1.0f) {
        remark("La marea rompe los cuerpos más lejos en la realidad; aquí ocurre cerca para poder verlo.");
    } else if (hole) {
        remark("Es tan grande que su marea en el horizonte es suave: se traga las rocas enteras.");
    }
    if (d.scene.type == SceneType::Pulsar) {
        remark("La marea rompe los cuerpos mucho más lejos en la realidad; aquí ocurre cerca para poder verlo.");
    }
    if (massive) remark("Gravedad adaptada a la escala del juego.");
    if (d.scene.asteroids > 0 && d.scene.type != SceneType::System) remark("Los asteroides son inventados.");
    return d;
}

Destination deepSpace() {
    Destination d;
    d.name = "Espacio profundo";
    d.category = "Exploración libre";
    d.description = "Vuelo sin destino por un universo generado.";
    return d;
}

}  // namespace

std::vector<Destination> loadDestinations(const std::string& path) {
    std::vector<Destination> destinations;
    try {
        std::ifstream file(path);
        if (!file) throw std::runtime_error("no se puede abrir");
        const json document = json::parse(file);
        int index = 0;
        for (const json& entry : document.at("destinos")) {
            ++index;
            try {
                destinations.push_back(readDestination(entry));
            } catch (const std::exception& error) {
                TraceLog(LOG_WARNING, "DESTINOS: se omite la entrada %d: %s", index, error.what());
            }
        }
    } catch (const std::exception& error) {
        TraceLog(LOG_WARNING, "DESTINOS: %s: %s", path.c_str(), error.what());
    }

    const auto free = std::find_if(destinations.begin(), destinations.end(),
                                   [](const Destination& d) { return d.scene.type == SceneType::Free; });
    if (free == destinations.end()) {
        destinations.insert(destinations.begin(), deepSpace());
    } else {
        std::rotate(destinations.begin(), free, free + 1);
    }
    return destinations;
}

#include "world/Scene.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/Noise.h"
#include "world/Planet.h"

namespace {

constexpr float kDiscTilt = 0.32f;  // inclinación de discos y chorros, en radianes
// Casi de canto al llegar: así se ve la parte de atrás del disco doblada por encima.
constexpr float kHoleDiscTilt = -0.12f;
constexpr float kSpotRadius = 3.8f;  // radio de la zona del disco donde golpea la materia
constexpr float kPlanetTilt = 0.3f;
constexpr float kNeutronGravity = 6.8e9f;  // 1,4 masas solares en 10 km, respecto al Sol
constexpr Vector3 kUp{0.0f, 1.0f, 0.0f};

Quaternion discRotation(SceneType type) {
    const bool hole = type == SceneType::BlackHole || type == SceneType::Quasar;
    return QuaternionFromAxisAngle({1.0f, 0.0f, 0.2f}, hole ? kHoleDiscTilt : kDiscTilt);
}

Color withAlpha(Color color, float alpha) {
    color.a = static_cast<unsigned char>(std::clamp(alpha, 0.0f, 1.0f) * 255.0f);
    return color;
}

void vertex(Vector3 p, Color c) {
    rlColor4ub(c.r, c.g, c.b, c.a);
    rlVertex3f(p.x, p.y, p.z);
}

// Corona plana entre dos radios, con colores que se mezclan de adentro hacia afuera.
void emitRing(Vector3 center, Vector3 axisA, Vector3 axisB, float inner, float outer, Color colorIn, Color colorOut) {
    constexpr int kSegments = 96;
    Vector3 previous = axisA;
    for (int i = 1; i <= kSegments; ++i) {
        const float angle = 2.0f * PI * static_cast<float>(i) / kSegments;
        const Vector3 current = axisA * std::cos(angle) + axisB * std::sin(angle);
        vertex(center + previous * inner, colorIn);
        vertex(center + previous * outer, colorOut);
        vertex(center + current * outer, colorOut);
        vertex(center + current * inner, colorIn);
        previous = current;
    }
}

// relative: gravedad real en la superficie respecto a la del Sol.
float massFor(float relative, float radius) {
    return config::kSolarGravity * std::pow(relative, config::kGravityCompression) * radius * radius;
}

Vector3 beamDirection(const Body& body) {
    // El eje magnético no coincide con el de giro: por eso los haces barren el cielo.
    return Vector3Normalize({0.75f * std::cos(body.spin), 0.65f, 0.75f * std::sin(body.spin)});
}

}  // namespace

void Scene::addWisp(Vector3 position, float size, Color color, SpriteCloud::Layer layer) {
    const auto shape = static_cast<SpriteShape>(std::uniform_int_distribution<int>(1, 4)(rng_));
    cloud_.add(position, size, color, shape, random(0.0f, 2.0f * PI), layer);
}

float Scene::random(float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(rng_);
}

Vector3 Scene::randomInSphere() {
    for (;;) {
        Vector3 p{};
        p.x = random(-1.0f, 1.0f);
        p.y = random(-1.0f, 1.0f);
        p.z = random(-1.0f, 1.0f);
        if (Vector3LengthSqr(p) <= 1.0f) return p;
    }
}

void Scene::build(const Destination& destination, unsigned int seed) {
    const SceneSpec& spec = destination.scene;
    type_ = spec.type;
    arrival_ = spec.arrival;
    center_ = {};
    dustRing_ = 0.0f;
    age_ = 0.0f;
    const auto reach = [&](float real, float limit) { return real > 1.0f ? std::min(real, limit) * spec.radius : 0.0f; };
    const bool compact = type_ != SceneType::Wormhole && type_ != SceneType::Nebula && type_ != SceneType::Galaxy;
    rockTide_ = compact ? reach(spec.rockTide, config::kRockTideReach) : 0.0f;
    // En una estrella normal ese límite queda casi en la superficie: no llega a verse.
    if (spec.rockTide < 1.5f) rockTide_ = 0.0f;
    shipTide_ = compact ? reach(spec.shipTide, config::kShipTideReach) : 0.0f;
    discOuter_ = spec.discOuter > 0.0f ? spec.discOuter : type_ == SceneType::Quasar ? 10.0f : 8.0f;
    flare_ = 0.0f;
    otherSide_ = false;
    frame_[0] = {1.0f, 0.0f, 0.0f};
    frame_[1] = {0.0f, 1.0f, 0.0f};
    frame_[2] = {0.0f, 0.0f, 1.0f};
    bodies_.clear();
    zone_ = {};
    zone_.count = spec.asteroids;
    zone_.inner = spec.asteroidsFrom;
    zone_.outer = spec.asteroidsTo;
    zone_.tideRadius = rockTide_;
    zone_.plunging = rockTide_ > 0.0f || type_ == SceneType::BlackHole || type_ == SceneType::Quasar;
    // Alrededor de una estrella con planetas, en el plano de estos; si no, en el del disco.
    if (type_ != SceneType::System) zone_.tilt = discRotation(type_);
    cloud_.clear();
    rng_.seed(seed);

    switch (type_) {
        case SceneType::Free:
        case SceneType::Lookout:
        case SceneType::SaturnWormhole:
        case SceneType::Gargantua:
        case SceneType::WaterPlanet:
        case SceneType::IcePlanet:
        case SceneType::Tesseract:
        case SceneType::SpinStation:
        case SceneType::WhiteHole: break;
        case SceneType::BlackHole:
        case SceneType::Quasar: addCentral(destination, Look::BlackHole); break;
        case SceneType::Pulsar: addCentral(destination, Look::NeutronStar); break;
        case SceneType::Star: addCentral(destination, Look::Star); break;
        case SceneType::System:
            addCentral(destination, Look::Star);
            addPlanets(spec);
            break;
        case SceneType::Nebula: buildNebula(spec); break;
        case SceneType::Galaxy: buildGalaxy(spec); break;
        case SceneType::Wormhole:
            addCentral(destination, Look::Wormhole);
            bodies_.front().name = "Boca A";
            break;
    }
    if (spec.lobes) addLobes(spec.radius);
    update(0.0f);
}

float Scene::innerRate() const {
    // Velocidad circular a 3 radios (0,612 c) entre esa distancia.
    return 0.6124f * config::kHoleLightSpeed / (3.0f * bodies_.front().radius);
}

DiscZone Scene::discZone() const {
    DiscZone zone;
    if (bodies_.empty() || rockTide_ <= 0.0f) return zone;
    const Body& body = bodies_.front();
    zone.center = {worldPosition(body), body.radius, body.mu, body.look == Look::BlackHole};
    zone.axis = Vector3RotateByQuaternion(kUp, discRotation(type_));
    zone.outer = std::max(body.disc ? discOuter_ * body.radius : 0.0f, rockTide_ * 1.3f);
    zone.hot = body.color;
    return zone;
}

void Scene::feed(float amount) {
    if (bodies_.empty() || !bodies_.front().disc) return;
    flare_ = std::min(flare_ + amount, 1.0f);
}

void Scene::shedGas(Debris& debris, float dt) {
    if (bodies_.size() < 2 || !bodies_[1].losesGas) return;
    const Body& star = bodies_[1];
    const Body& hole = bodies_.front();
    const Vector3 outward = Vector3Normalize(star.position - hole.position);
    const float start = Vector3Distance(star.position, hole.position) - star.radius * star.stretch * 0.97f;
    const Vector3 axis = Vector3RotateByQuaternion(kUp, discRotation(type_));
    const Vector3 along = Vector3Normalize(Vector3CrossProduct(axis, outward));
    const Attractor center{{}, hole.radius, hole.mu, true};
    // Sale por la punta más cercana al agujero, con giro suficiente para llegar al disco.
    const Vector3 velocity = along * (circularSpeed(center, start) * 0.62f) - outward * 45.0f;
    for (gas_ += config::kGasPerSecond * dt; gas_ >= 1.0f; gas_ -= 1.0f) {
        const Vector3 jitter = randomInSphere();
        debris.emit(worldPosition(hole) + outward * start + jitter * (star.radius * 0.07f), velocity + jitter * 5.0f,
                    random(1.2f, 3.2f), star.color);
    }
}

Vector3 Scene::seenPosition(const Body& body, Vector3 eye) const {
    const bool hole = !bodies_.empty() && bodies_.front().look == Look::BlackHole;
    return apparentPosition(worldPosition(body), eye, center_, hole ? bodies_.front().radius : 0.0f);
}

LensScene Scene::lens() const {
    LensScene lens;
    if (bodies_.empty()) return lens;
    const Body& body = bodies_.front();
    lens.wormhole = body.look == Look::Wormhole;
    lens.active = lens.wormhole || body.look == Look::BlackHole;
    lens.center = worldPosition(body);
    lens.radius = body.radius;
    lens.color = body.color;
    lens.disc = body.disc;
    lens.discAxis = Vector3RotateByQuaternion(kUp, discRotation(type_));
    lens.discSide = Vector3RotateByQuaternion({1.0f, 0.0f, 0.0f}, discRotation(type_));
    lens.halo = type_ == SceneType::Quasar ? 0.35f : 0.0f;
    lens.discOuter = discOuter_;
    lens.discRate = innerRate();
    lens.hotSpot = (lens.discSide * std::cos(spotAngle_) + Vector3CrossProduct(lens.discAxis, lens.discSide) * std::sin(spotAngle_)) *
                   kSpotRadius;
    lens.flare = flare_;
    if (bodies_.size() > 1) {
        const Body& companion = bodies_[1];
        lens.starRadius = companion.radius;
        lens.starStretch = companion.stretch;
        lens.starPosition = worldPosition(companion);
        lens.starColor = companion.color;
        lens.starCells = companion.cells;
        lens.starActivity = companion.activity;
    }
    lens.otherSide = otherSide_;
    std::copy(std::begin(frame_), std::end(frame_), std::begin(lens.frame));
    return lens;
}

void Scene::crossWormhole(Vector3 normal) {
    reflectFrame(frame_, normal);
    otherSide_ = !otherSide_;
    bodies_.front().name = otherSide_ ? "Boca B" : "Boca A";
}

void Scene::addGravity(GravityField& field) const {
    for (const Body& body : bodies_) {
        field.add({worldPosition(body), body.radius, body.mu, body.look == Look::BlackHole});
    }
    if (!bodies_.empty()) field.holdStill(worldPosition(bodies_.front()));
}

OrbitZone Scene::asteroidZone() const {
    OrbitZone zone = zone_;
    if (bodies_.empty()) {
        zone.count = 0;
        return zone;
    }
    const Body& body = bodies_.front();
    // Sin disco que brille, a los asteroides los ilumina la compañera.
    const bool dark = body.look == Look::BlackHole && !body.disc && bodies_.size() > 1;
    zone.light = worldPosition(dark ? bodies_[1] : body);
    zone.center = {worldPosition(body), body.radius, body.mu, body.look == Look::BlackHole};
    return zone;
}

void Scene::addCentral(const Destination& destination, Look look) {
    const SceneSpec& spec = destination.scene;
    Body body;
    body.name = type_ == SceneType::System ? "" : destination.name;
    body.look = look;
    body.radius = spec.radius;
    body.color = spec.color;
    body.disc = spec.disc;
    body.jets = spec.jets;
    body.beams = look == Look::NeutronStar && spec.beams;
    body.cells = look == Look::NeutronStar ? 2.0f : spec.cells;
    body.activity = look == Look::NeutronStar ? 0.05f : spec.activity;
    body.field = spec.field;
    body.wind = spec.wind;
    body.spinPeriod = spec.spinPeriod;
    // Agujero negro: r = 2GM/c², la masa sale del tamaño del horizonte.
    body.mu = look == Look::BlackHole ? 0.5f * config::kHoleLightSpeed * config::kHoleLightSpeed * spec.radius
                                      : massFor(spec.gravity, spec.radius);
    if (look == Look::Wormhole) body.mu = 0.0f;  // la métrica de Ellis no atrae
    bodies_.push_back(body);

    if (!spec.companion.present) return;
    Body companion;
    companion.name = spec.companion.name;
    companion.radius = spec.companion.radius;
    companion.color = spec.companion.color;
    companion.orbit = spec.companion.orbit;
    companion.orbitPeriod = spec.companion.period;
    companion.phase = 0.4f;
    companion.stretch = spec.companion.stretch;
    companion.losesGas = spec.companion.losesGas;
    companion.mu = massFor(1.0f, companion.radius);
    bodies_.push_back(companion);
}

void Scene::addPlanets(const SceneSpec& spec) {
    for (const PlanetSpec& planet : spec.planets) {
        Body body;
        body.name = planet.name;
        body.look = Look::Planet;
        body.surface = planet.surface;
        body.rings = planet.rings;
        // Compresión que conserva el orden: a escala real serían puntos invisibles.
        body.radius = 14.0f * std::pow(planet.radiusKm / 6371.0f, 0.6f);
        body.orbit = spec.radius * 2.0f + 650.0f * std::sqrt(planet.orbitAu / spec.referenceAu);
        constexpr float kEarthToSun = 9.8f / 274.0f;
        body.mu = massFor(planet.gravity * kEarthToSun, body.radius);
        // El de referencia tarda 10 minutos; entre ellos se mantiene la proporción real.
        body.orbitPeriod = 600.0f * planet.periodDays / spec.referenceDays;
        body.phase = random(0.0f, 2.0f * PI);
        body.spinPeriod = random(40.0f, 90.0f);
        bodies_.push_back(body);
    }
}

void Scene::addLobes(float radius) {
    for (int i = 0; i < 420; ++i) {
        const float side = i % 2 == 0 ? 1.0f : -1.0f;
        const Vector3 p = Vector3Normalize(randomInSphere());
        const Vector3 position{p.x * radius * 2.4f, (p.y * 2.6f + side * 2.7f) * radius, p.z * radius * 2.4f};
        const Color gas = ColorLerp({255, 140, 85, 255}, {255, 205, 175, 255}, random(0.0f, 1.0f));
        addWisp(position, radius * random(0.5f, 1.0f), withAlpha(gas, random(0.10f, 0.24f)));
        // Cáscara de polvo: da relieve a los lóbulos.
        if (i % 4 == 0) {
            addWisp(position * 1.03f, radius * random(0.3f, 0.6f), withAlpha({45, 18, 12, 255}, 0.35f),
                    SpriteCloud::Layer::Dust);
        }
    }
}

void Scene::buildNebula(const SceneSpec& spec) {
    const float radius = spec.radius;
    const auto color = [&](std::size_t i) { return spec.palette[i % spec.palette.size()]; };
    const auto noiseSeed = static_cast<unsigned int>(rng_());

    if (spec.shape == "pilares") {
        for (int i = 0; i < 170; ++i) {  // resplandor del fondo
            const Vector3 p = randomInSphere();
            const Color glow = ColorLerp(color(1), {120, 190, 150, 255}, random(0.0f, 1.0f));
            addWisp({p.x * radius * 1.4f, p.y * radius * 1.1f, p.z * radius * 0.4f - radius * 0.55f},
                    radius * random(0.3f, 0.55f), withAlpha(glow, random(0.08f, 0.17f)));
        }
        const Vector3 bases[] = {{-0.5f, 1.65f, 0.0f}, {0.02f, 1.3f, 0.12f}, {0.45f, 0.95f, -0.08f}};  // y: altura
        for (const Vector3& base : bases) {
            for (int i = 0; i < 620; ++i) {
                const float t = random(0.0f, 1.0f);
                const float bumps = valueNoise({t * 7.0f, base.x * 9.0f, 0.0f}, noiseSeed);
                const float width = Lerp(0.19f, 0.075f, t) * (0.7f + 0.7f * bumps);
                const float bend = 0.09f * std::sin(t * 5.0f + base.x * 8.0f);
                const Vector3 p = randomInSphere();
                const Vector3 position{base.x + bend + p.x * width, -0.85f + t * base.y, base.z + p.z * width};
                const Color dust = ColorLerp({46, 26, 18, 255}, {104, 62, 36, 255}, random(0.0f, 1.0f));
                addWisp(position * radius, radius * random(0.05f, 0.10f), withAlpha(dust, random(0.5f, 0.85f)),
                        SpriteCloud::Layer::Dust);
                // Las estrellas jóvenes de arriba iluminan la punta y un costado.
                if (p.x > 0.55f || t > 0.94f) {
                    addWisp({position.x * radius, position.y * radius, (position.z + 0.02f) * radius},
                            radius * random(0.02f, 0.05f), withAlpha(color(2), random(0.25f, 0.55f)),
                            SpriteCloud::Layer::Front);
                }
            }
        }
        for (int i = 0; i < 60; ++i) {  // estrellas recién nacidas
            cloud_.add(randomInSphere() * (radius * 1.2f), radius * random(0.004f, 0.012f),
                       withAlpha({225, 235, 255, 255}, random(0.6f, 1.0f)), SpriteShape::Soft, 0.0f,
                       SpriteCloud::Layer::Front);
        }
    } else if (spec.shape == "filamentos") {
        const Vector3 stretch{1.25f, 0.85f, 0.9f};
        for (int i = 0; i < 150; ++i) {  // brillo interior del viento del púlsar
            addWisp(randomInSphere() * stretch * (radius * 0.65f), radius * random(0.2f, 0.4f),
                    withAlpha(color(1), random(0.10f, 0.20f)));
        }
        for (int strand = 0; strand < 85; ++strand) {
            // Cada filamento serpentea sobre la cáscara en expansión.
            Vector3 direction = Vector3Normalize(randomInSphere());
            Vector3 heading = Vector3Normalize(Vector3CrossProduct(direction, randomInSphere()));
            const float depth = random(0.62f, 1.0f);
            const Color tint = strand % 4 == 0 ? color(2) : ColorLerp(color(0), {255, 195, 120, 255}, random(0.0f, 0.7f));
            const int steps = std::uniform_int_distribution<int>(18, 46)(rng_);
            for (int i = 0; i < steps; ++i) {
                heading = Vector3Normalize(heading + randomInSphere() * 0.45f);
                direction = Vector3Normalize(direction + heading * 0.028f);
                const float ends = std::sin(PI * static_cast<float>(i + 1) / static_cast<float>(steps + 1));
                const float ripple = depth + 0.04f * std::sin(static_cast<float>(i) * 0.4f);
                addWisp(direction * stretch * (radius * ripple), radius * (0.012f + 0.028f * ends),
                        withAlpha(tint, 0.35f + 0.5f * ends), SpriteCloud::Layer::Front);
            }
        }
    } else {
        int placed = 0;
        for (int attempt = 0; attempt < 9000 && placed < 560; ++attempt) {
            const Vector3 p = randomInSphere();
            // Cavidad central despejada por la radiación de las estrellas jóvenes.
            const float hollow = 0.22f * (1.0f - smoothRange(0.05f, 0.35f, Vector3Length(p)));
            const float density = fractalNoise(p * 2.4f, 4, noiseSeed) - 0.22f * Vector3Length(p) - hollow;
            if (density < 0.34f) continue;
            const float hue = fractalNoise(p * 1.8f, 2, noiseSeed + 50);
            const Color mixed = hue < 0.5f ? ColorLerp(color(0), color(1), smoothRange(0.35f, 0.5f, hue))
                                           : ColorLerp(color(1), color(2), smoothRange(0.5f, 0.65f, hue));
            const Vector3 position = p * Vector3{1.2f, 0.8f, 1.0f} * radius;
            addWisp(position, radius * random(0.16f, 0.36f), withAlpha(mixed, random(0.07f, 0.17f)));
            if (placed % 6 == 0) {
                addWisp(position * 1.06f, radius * random(0.10f, 0.24f), withAlpha({26, 12, 16, 255}, 0.45f),
                        SpriteCloud::Layer::Dust);
            }
            ++placed;
        }
        for (int i = 0; i < 140; ++i) {  // cúmulo de estrellas jóvenes
            cloud_.add(randomInSphere() * randomInSphere() * (radius * 0.9f), radius * random(0.003f, 0.008f),
                       withAlpha({205, 220, 255, 255}, random(0.5f, 1.0f)), SpriteShape::Soft, 0.0f,
                       SpriteCloud::Layer::Front);
        }
    }

    for (int i = 0; i < spec.stars; ++i) {
        Body star;
        star.radius = random(7.0f, 13.0f);
        star.color = {190, 210, 255, 255};
        star.activity = 0.0f;
        star.position = randomInSphere() * 90.0f;
        bodies_.push_back(star);
    }
    if (spec.pulsar) {
        Body pulsar;
        pulsar.name = "Púlsar";
        pulsar.look = Look::NeutronStar;
        pulsar.radius = 12.0f;
        pulsar.color = {180, 210, 255, 255};
        pulsar.beams = true;
        pulsar.spinPeriod = 4.0f;
        pulsar.activity = 0.0f;
        pulsar.wind = true;
        pulsar.mu = massFor(kNeutronGravity, pulsar.radius);
        bodies_.push_back(pulsar);
    }
}

void Scene::addSpiral(const SceneSpec& spec, Vector3 center, float radius, Quaternion tilt, int count) {
    std::normal_distribution<float> normal(0.0f, 1.0f);
    const auto place = [&](Vector3 p, float size, Color color) {
        cloud_.add(center + Vector3RotateByQuaternion(p, tilt), size, color);
    };
    std::uniform_int_distribution<int> armIndex(0, spec.arms - 1);
    const int bulge = count / 5;
    for (int i = 0; i < bulge; ++i) {
        Vector3 p{};
        p.x = normal(rng_) * 0.09f;
        p.y = normal(rng_) * 0.055f;
        p.z = normal(rng_) * 0.09f;
        if (spec.bar) p.x *= 2.6f;
        place(p * radius, radius * random(0.002f, 0.006f), withAlpha({255, 225, 175, 255}, random(0.4f, 0.9f)));
    }
    const float start = spec.bar ? 0.22f : 0.08f;
    for (int i = bulge; i < count; ++i) {
        const float r = start + (1.0f - start) * std::pow(random(0.0f, 1.0f), 0.8f);
        const bool inArm = random(0.0f, 1.0f) < 0.78f;
        const float arm = 2.0f * PI * static_cast<float>(armIndex(rng_)) / static_cast<float>(spec.arms);
        const float angle = inArm ? arm + 2.9f * std::log(r / start) / std::log(1.0f / start) * 1.6f + normal(rng_) * 0.17f
                                  : random(0.0f, 2.0f * PI);
        Vector3 p{};
        p.x = r * std::cos(angle);
        p.y = normal(rng_) * 0.012f;
        p.z = r * std::sin(angle);
        const float fade = 1.0f - 0.7f * r;
        Color color = inArm ? Color{150, 185, 255, 255} : Color{255, 230, 195, 255};
        if (inArm && i % 23 == 0) color = {255, 120, 165, 255};  // zonas de formación estelar
        place(p * radius, radius * random(0.0015f, 0.0045f), withAlpha(color, fade * random(0.35f, 0.95f)));
        if (inArm && i % 16 == 0) {  // brillo difuso de los brazos
            addWisp(center + Vector3RotateByQuaternion(p * radius, tilt), radius * random(0.06f, 0.12f),
                    withAlpha(color, 0.34f * fade));
        }
        if (inArm && i % 14 == 0) {  // polvo en el borde interior de cada brazo
            const Vector3 lane = p * 0.93f;
            addWisp(center + Vector3RotateByQuaternion(lane * radius, tilt), radius * random(0.025f, 0.055f),
                    withAlpha({22, 13, 12, 255}, 0.38f * fade), SpriteCloud::Layer::Dust);
        }
    }
    for (int i = 0; i < 14; ++i) {
        place(randomInSphere() * Vector3{0.12f, 0.05f, 0.12f} * radius, radius * random(0.12f, 0.22f),
              withAlpha({255, 215, 165, 255}, 0.12f));
    }
}

void Scene::buildGalaxy(const SceneSpec& spec) {
    const float radius = spec.radius;
    const Quaternion flat = QuaternionFromAxisAngle({1.0f, 0.0f, 0.0f}, 0.35f);
    std::normal_distribution<float> normal(0.0f, 1.0f);

    if (spec.shape == "sombrero") {
        const Quaternion tilt = QuaternionFromAxisAngle({1.0f, 0.0f, 0.0f}, -0.22f);
        for (int i = 0; i < 3500; ++i) {
            Vector3 p{};
            p.x = normal(rng_) * 0.24f;
            p.y = normal(rng_) * 0.15f;
            p.z = normal(rng_) * 0.24f;
            cloud_.add(p * radius, radius * random(0.002f, 0.005f), withAlpha({255, 228, 190, 255}, random(0.3f, 0.8f)));
        }
        for (int i = 0; i < 3500; ++i) {
            const float r = random(0.55f, 1.0f);
            const float angle = random(0.0f, 2.0f * PI);
            const Vector3 p{r * std::cos(angle), normal(rng_) * 0.008f, r * std::sin(angle)};
            cloud_.add(Vector3RotateByQuaternion(p, tilt) * radius, radius * random(0.002f, 0.004f),
                       withAlpha({225, 215, 215, 255}, random(0.25f, 0.6f)));
        }
        for (int i = 0; i < 30; ++i) {
            cloud_.add(randomInSphere() * Vector3{0.3f, 0.16f, 0.3f} * radius, radius * random(0.2f, 0.35f),
                       withAlpha({255, 220, 175, 255}, 0.12f));
        }
        dustRing_ = radius;
        return;
    }
    if (spec.shape == "choque") {
        const Quaternion a = QuaternionFromAxisAngle({1.0f, 0.0f, 0.3f}, 0.7f);
        const Quaternion b = QuaternionFromAxisAngle({0.4f, 0.0f, 1.0f}, -0.8f);
        addSpiral(spec, {-0.28f * radius, 0.0f, 0.0f}, radius * 0.5f, a, 3200);
        addSpiral(spec, {0.28f * radius, 0.05f * radius, 0.1f * radius}, radius * 0.45f, b, 3000);
        for (const float side : {-1.0f, 1.0f}) {  // colas de marea
            for (int i = 0; i < 1100; ++i) {
                const float t = random(0.0f, 1.0f);
                const float spread = 0.02f + 0.05f * t;
                const Vector3 p{side * (0.35f + 1.1f * std::sin(t * 1.9f)) + normal(rng_) * spread,
                                1.5f * t * t + normal(rng_) * spread, side * 0.25f * t + normal(rng_) * spread};
                cloud_.add(p * radius, radius * random(0.002f, 0.004f),
                           withAlpha({165, 190, 255, 255}, (1.0f - 0.7f * t) * random(0.3f, 0.8f)));
            }
        }
        return;
    }
    addSpiral(spec, {}, radius, flat, 8500);
    if (spec.satellite) {
        addSpiral(spec, {radius * 1.12f, 0.12f * radius, -0.25f * radius}, radius * 0.25f,
                  QuaternionFromAxisAngle({0.3f, 0.0f, 1.0f}, 0.6f), 1400);
    }
}

void Scene::update(float dt) {
    age_ += dt;
    flare_ *= std::exp(-dt / config::kFlareTime);
    // El punto caliente gira con el gas a su distancia.
    if (!bodies_.empty()) {
        const float rate = 2.0f * std::sqrt(3.0f) / (std::sqrt(kSpotRadius) * (kSpotRadius - 1.0f));
        spotAngle_ = std::remainder(spotAngle_ + innerRate() * rate * dt, 2.0f * PI);
    }
    for (Body& body : bodies_) {
        body.spin = std::remainder(body.spin + 2.0f * PI * dt / body.spinPeriod, 2.0f * PI);
        if (body.orbit <= 0.0f) continue;
        body.phase = std::remainder(body.phase + 2.0f * PI * dt / body.orbitPeriod, 2.0f * PI);
        body.position = {body.orbit * std::cos(body.phase), 0.0f, -body.orbit * std::sin(body.phase)};
    }
}

void Scene::drawSolid(const BodyPainter& painter, bool lensed) const {
    if (lensed) return;
    for (const Body& body : bodies_) {
        const Vector3 position = worldPosition(body);
        switch (body.look) {
            case Look::Planet:
                painter.planet(position, body.radius, rotationOf(kPlanetTilt, body.spin), body.surface,
                               Vector3Normalize(center_ - position), 1.0f);
                break;
            case Look::Star:
            case Look::NeutronStar:
                painter.star(position, body.radius, body.spin, body.color, body.cells, body.activity);
                break;
            case Look::BlackHole: painter.sphere(position, body.radius, BLACK); break;
            case Look::Wormhole: painter.sphere(position, body.radius, ColorBrightness(body.color, -0.85f)); break;
        }
    }
}

void Scene::drawOrbitsAndDust() const {
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    rlBegin(RL_QUADS);
    if (type_ == SceneType::System) {
        for (const Body& body : bodies_) {
            if (body.orbit <= 0.0f) continue;
            const Color line{110, 140, 190, 60};
            emitRing(center_, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, body.orbit - 1.2f, body.orbit + 1.2f, line, line);
        }
    }
    if (dustRing_ > 0.0f) {
        const Quaternion dust = QuaternionFromAxisAngle({1.0f, 0.0f, 0.0f}, -0.22f);
        const Vector3 a = Vector3RotateByQuaternion({1.0f, 0.0f, 0.0f}, dust);
        const Vector3 b = Vector3RotateByQuaternion({0.0f, 0.0f, 1.0f}, dust);
        emitRing(center_, a, b, dustRing_ * 0.72f, dustRing_ * 0.86f, {25, 16, 12, 0}, {25, 16, 12, 235});
        emitRing(center_, a, b, dustRing_ * 0.86f, dustRing_ * 0.98f, {25, 16, 12, 235}, {25, 16, 12, 0});
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

void Scene::drawBeams(const BodyPainter& painter, float opacity) const {
    const Vector3 discUp = Vector3RotateByQuaternion(kUp, discRotation(type_));
    painter.beginBeams();
    for (const Body& body : bodies_) {
        const Vector3 position = worldPosition(body);
        const float r = body.radius;
        for (const float s : {-1.0f, 1.0f}) {
            if (body.jets && body.look == Look::NeutronStar) {
                painter.beam(position + discUp * (r * s), discUp * s, r * 9.0f, r * 0.3f, r * 0.9f,
                             withAlpha(body.color, 0.45f), 1);
            } else if (body.jets) {
                const float length = type_ == SceneType::Quasar ? 20.0f : 14.0f;
                painter.beam(position + discUp * (r * 1.1f * s), discUp * s, r * length, r * 0.3f, r * 1.7f,
                             withAlpha({135, 170, 255, 255}, 0.95f * opacity), 1);
            }
            if (body.beams) {
                const Vector3 axis = beamDirection(body);
                painter.beam(position + axis * (r * 0.8f * s), axis * s, r * 18.0f, r * 0.35f, r * 2.6f,
                             withAlpha(body.color, 0.9f), 0);
            }
        }
        if (body.field <= 0.0f) continue;

        // Líneas de un dipolo: r = L sen²θ, alrededor del eje magnético.
        const Vector3 axis = beamDirection(body);
        const Vector3 sideA = Vector3Normalize(Vector3CrossProduct(axis, kUp));
        const Vector3 sideB = Vector3CrossProduct(axis, sideA);
        constexpr int kLines = 10;
        constexpr int kSteps = 22;
        for (const float shell : {2.6f, 4.2f, 6.4f}) {
            if (shell > 5.0f && body.field < 0.6f) continue;
            const float start = std::asin(std::sqrt(1.0f / shell));
            for (int line = 0; line < kLines; ++line) {
                const float turn = 2.0f * PI * static_cast<float>(line) / kLines;
                const Vector3 out = sideA * std::cos(turn) + sideB * std::sin(turn);
                Vector3 previous{};
                for (int i = 0; i <= kSteps; ++i) {
                    const float theta = Lerp(start, PI - start, static_cast<float>(i) / kSteps);
                    const float distance = r * shell * std::sin(theta) * std::sin(theta);
                    const Vector3 point = position + axis * (distance * std::cos(theta)) + out * (distance * std::sin(theta));
                    if (i > 0) painter.line(previous, point, r * 0.045f, withAlpha(body.color, 0.55f * body.field));
                    previous = point;
                }
            }
        }
    }
    painter.endBeams();
}

void Scene::drawLights(const Camera3D& camera, const BodyPainter& painter, float beams) const {
    if (type_ != SceneType::Galaxy) drawOrbitsAndDust();
    cloud_.draw(camera, center_);
    if (type_ == SceneType::Galaxy) drawOrbitsAndDust();

    const Quaternion tilt = discRotation(type_);
    for (const Body& body : bodies_) {
        const Vector3 position = worldPosition(body);
        const Vector3 sun = Vector3Normalize(center_ - position);
        const float r = body.radius;
        if (body.look == Look::Planet) painter.atmosphere(position, r, body.surface, sun, 1.0f);
        if (body.rings) painter.planetRings(position, tilt, r, {226, 202, 160, 255}, sun);
        if (body.look == Look::Star) {
            const float breath = 1.0f + 0.03f * std::sin(age_ * 0.7f);
            // Tras un agujero negro el halo se desplaza con la imagen, y se apaga
            // cuando esta se abre en un anillo.
            const Vector3 seen = seenPosition(body, camera.position);
            const float shown = smoothRange(0.35f, 0.9f, r / (r + Vector3Distance(seen, position)));
            cloud_.drawGlow(camera, seen, r * 2.4f, withAlpha(body.color, 0.75f * shown));
            cloud_.drawGlow(camera, seen, r * 3.4f * breath, withAlpha(body.color, (0.4f + 0.4f * body.activity) * shown),
                            SpriteShape::Corona, age_ * 0.01f);
        }
        if (body.look == Look::NeutronStar) {
            // El magnetar parpadea de forma irregular, como en sus destellos.
            const float burst = body.field > 0.6f ? 1.0f + 1.6f * smoothRange(0.72f, 0.9f, valueNoise({age_ * 2.3f, 0.5f, 0.5f}, 5)) : 1.0f;
            cloud_.drawGlow(camera, position, r * 5.0f * burst, withAlpha(body.color, 0.9f));
            cloud_.drawGlow(camera, position, r * 2.2f, WHITE);
        }
        if (body.wind) painter.pulsarWind(position, tilt, r * 1.8f, r * 7.0f, withAlpha(body.color, 0.8f));
    }

    if (beams > 0.0f) drawBeams(painter, beams);
}

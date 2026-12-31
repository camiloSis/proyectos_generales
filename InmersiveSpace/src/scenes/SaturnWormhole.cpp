#include "scenes/SaturnWormhole.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"
#include "world/GravityLens.h"

namespace {

constexpr float kSaturnRadius = 900.0f;
constexpr float kFlatten = 60268.0f / 54364.0f;  // ecuador entre polo
constexpr float kSpinPeriod = 240.0f;            // segundos; el real es de unas 10,7 horas
// Posición de Saturno, eje inclinado 26,73° y Sol: elegidos para ver los anillos abiertos,
// su cara iluminada y la sombra del planeta sobre ellos.
constexpr Vector3 kSaturnOffset{-2100.0f, 420.0f, -3500.0f};
const Vector3 kAxis = Vector3Normalize({0.30f, 0.8932f, 0.3347f});
const Vector3 kSun = Vector3Normalize({0.80f, 0.42f, 0.42f});

// La nave en anillo va delante de la boca, con el eje entre el Sol y la llegada: así se ve su
// cara iluminada, en escorzo. En ejes del universo de Saturno.
constexpr Vector3 kRingPlace{88.0f, 52.0f, 560.0f};
const Vector3 kRingAxis = Vector3Normalize({0.46f, 0.24f, 0.86f});
const Vector3 kRingSide = Vector3Normalize(Vector3CrossProduct({0.0f, 1.0f, 0.0f}, kRingAxis));
const Vector3 kRingFrame[3] = {kRingSide, Vector3CrossProduct(kRingAxis, kRingSide), kRingAxis};
// Dos naves en órbitas vecinas se ven, una a la otra, recorrer una elipse el doble de larga
// en el sentido de la órbita que hacia el planeta.
constexpr float kSway = 14.0f;
constexpr float kSwayPeriod = 240.0f;

constexpr float kMinRadius = 45.0f;
constexpr float kMaxRadius = 180.0f;
constexpr float kMaxHalfLength = 400.0f;
constexpr float kReshapeRate = 60.0f;  // unidades por segundo
// El túnel no cabe en el espacio plano por el que vuela la nave: su largo se reparte en esta
// franja junto a la garganta, en radios.
constexpr float kMouthReach = 2.5f;

float distanceToSaturn(Vector3 offset) {
    // Estirado a lo largo del eje, el planeta es una esfera.
    return Vector3Length(offset + kAxis * (Vector3DotProduct(offset, kAxis) * (kFlatten - 1.0f)));
}

}  // namespace

SaturnWormhole::SaturnWormhole(const ScenarioResources& resources, const SceneSpec& spec)
    : FlightScenario(resources),
      screen_(GenMeshPlane(2.0f, 2.0f, 1, 1)),
      lens_("lens", "saturnhole"),
      skies_(spec.panoramas),
      stars_(config::kNearStars, config::kNearStarRange, 0.12f, config::kSeed + 4),
      radius_(spec.radius),
      saturn_(kSaturnOffset) {
    placeShip({0.0f, spec.arrival * 0.08f, spec.arrival}, 0.0f, -0.08f);
    light_ = sunHere();
}

SaturnWormhole::~SaturnWormhole() {
    UnloadMesh(screen_);
}

Vector3 SaturnWormhole::toHere(Vector3 v) const {
    // La inversa de una matriz ortogonal es su traspuesta.
    return {Vector3DotProduct(frame_[0], v), Vector3DotProduct(frame_[1], v), Vector3DotProduct(frame_[2], v)};
}

Vector3 SaturnWormhole::saturnCenter() const {
    return center_ + toHere(saturn_);
}

Vector3 SaturnWormhole::ringCenter() const {
    static const Vector3 toSaturn = Vector3Normalize(kSaturnOffset);
    static const Vector3 onward = Vector3Normalize(Vector3CrossProduct(kAxis, toSaturn));
    const Vector3 sway = toSaturn * (kSway * std::cos(orbit_)) + onward * (2.0f * kSway * std::sin(orbit_));
    return center_ + toHere(kRingPlace + sway);
}

Vector3 SaturnWormhole::fromRing() const {
    const Vector3 offset = ship_.position() - ringCenter();
    return {Vector3DotProduct(offset, toHere(kRingFrame[0])), Vector3DotProduct(offset, toHere(kRingFrame[1])),
            Vector3DotProduct(offset, toHere(kRingFrame[2]))};
}

void SaturnWormhole::say(const char* text) {
    message_ = text;
    messageTime_ = config::kMessageTime;
}

float SaturnWormhole::enginePace() const {
    // Lejos de todo el motor rinde más: Saturno queda a miles de unidades.
    float clear = Vector3Distance(ship_.position(), center_) - radius_;
    if (!otherSide_) clear = std::min(clear, distanceToSaturn(ship_.position() - saturnCenter()) - kSaturnRadius);
    // Junto al anillo, despacio: es pequeño.
    if (!otherSide_) clear = std::min(clear, Vector3Distance(ship_.position(), ringCenter()));
    // Dentro del túnel cada unidad recorrida equivale a varias (la derivada de depthAt).
    const float distance = Vector3Distance(ship_.position(), center_) / radius_;
    const float outside = std::min(std::sqrt(std::max(distance * distance - 1.0f, 0.0f)) / kMouthReach, 1.0f);
    const float stretch = 1.0f + 0.5f * PI / kMouthReach * halfLength_ / radius_ * std::cos(0.5f * PI * outside);
    return Clamp(clear / 500.0f, 1.0f, 4.0f) * std::max(1.0f / stretch, 0.4f);
}

float SaturnWormhole::depthAt(float distance) const {
    const float outside = std::sqrt(std::max(distance * distance - 1.0f, 0.0f));
    return outside + halfLength_ / radius_ * std::sin(0.5f * PI * std::min(outside / kMouthReach, 1.0f));
}

void SaturnWormhole::reshape(const InputState& input, float dt) {
    halfLength_ = Clamp(halfLength_ + input.adjust * kReshapeRate * dt, 0.0f, kMaxHalfLength);
    if (input.resize == 0.0f) return;
    // La garganta no crece hasta tragarse a la nave: se cruza volando.
    const float room = Vector3Distance(ship_.position(), center_) * 0.95f;
    const float wanted = Clamp(radius_ + input.resize * kReshapeRate * dt, kMinRadius, kMaxRadius);
    if (wanted < radius_ || wanted < room) radius_ = wanted;
}

void SaturnWormhole::updatePlace(const InputState& input, float dt) {
    reshape(input, dt);
    crossThroat();
    ring_.update(dt);
    orbit_ = std::fmod(orbit_ + 2.0f * PI / kSwayPeriod * dt, 2.0f * PI);
    if (!otherSide_) {
        touchSaturn();
        touchRing();
    }
    // Al cruzar cambia de sol: la luz sobre la nave gira poco a poco.
    light_ = Vector3Normalize(Vector3Lerp(light_, sunHere(), 1.0f - std::exp(-3.0f * dt)));
    stars_.update(ship_.position());
    messageTime_ -= dt;
    if (messageTime_ <= 0.0f) message_.clear();
}

void SaturnWormhole::crossThroat() {
    const Vector3 offset = ship_.position() - center_;
    const float distance = Vector3Length(offset);
    if (distance >= radius_ || distance <= 0.0f) return;
    // Lo que avanzó más allá de la garganta queda del otro lado. En estas coordenadas el
    // rumbo no cambia: la nave sigue de largo.
    const Vector3 normal = offset / distance;
    ship_.shift(normal * (-2.0f * radius_));
    reflectFrame(frame_, normal);
    otherSide_ = !otherSide_;
    play(SoundCue::Portal, 0.9f);
    say(otherSide_ ? "Cruzaste el agujero de gusano: este es el otro universo." : "Estás de vuelta junto a Saturno.");
}

void SaturnWormhole::touchSaturn() {
    const Vector3 offset = ship_.position() - saturnCenter();
    const float distance = distanceToSaturn(offset);
    const float limit = kSaturnRadius + config::kShipRadius * 3.0f;
    if (distance >= limit) return;
    ship_.shift(offset * (limit / std::max(distance, 1.0f) - 1.0f));
    ship_.bounce(Vector3Normalize(offset), config::kKnockSpeed);
    play(SoundCue::Crash, 0.5f);
    say("Saturno es gas, sin suelo donde posarse. La nave rebota para no hundirse.");
}

void SaturnWormhole::touchRing() {
    const Vector3 local = fromRing();
    const float limit = config::kShipRadius;
    const float gap = ring_.distance(local);
    if (gap >= limit) return;
    // Hacia donde crece la distancia: la perpendicular a la superficie.
    constexpr float kStep = 0.05f;
    const Vector3 slope{ring_.distance(local + Vector3{kStep, 0.0f, 0.0f}) - ring_.distance(local - Vector3{kStep, 0.0f, 0.0f}),
                        ring_.distance(local + Vector3{0.0f, kStep, 0.0f}) - ring_.distance(local - Vector3{0.0f, kStep, 0.0f}),
                        ring_.distance(local + Vector3{0.0f, 0.0f, kStep}) - ring_.distance(local - Vector3{0.0f, 0.0f, kStep})};
    if (Vector3Length(slope) < 1e-4f) return;
    const Vector3 away = Vector3Normalize(slope);
    const Vector3 normal = toHere(kRingFrame[0]) * away.x + toHere(kRingFrame[1]) * away.y + toHere(kRingFrame[2]) * away.z;
    ship_.shift(normal * (limit - gap));
    ship_.bounce(normal, config::kSurfaceKnockSpeed);
    play(SoundCue::Crash, 0.4f);
    say("Rozaste la nave en anillo. Acércate más despacio.");
}

void SaturnWormhole::shiftPlace(Vector3 offset) {
    center_ += offset;
    stars_.shift(offset);
}

void SaturnWormhole::travel(float warp, float dt) {
    FlightScenario::travel(warp, dt);
    ring_.update(dt);
    stars_.shift(ship_.forward() * (-warp * config::kTravelStarSpeed * dt));
    stars_.update(ship_.position());
}

std::string SaturnWormhole::status() const {
    const float hole = Vector3Distance(ship_.position(), center_);
    const char* shape = TextFormat("Radio: %.0f    Semilongitud: %.0f", static_cast<double>(radius_), static_cast<double>(halfLength_));
    if (otherSide_) return TextFormat("Al gusano: %.0f    Otro universo    %s", static_cast<double>(hole), shape);
    const float saturn = distanceToSaturn(ship_.position() - saturnCenter()) - kSaturnRadius;
    return TextFormat("Al gusano: %.0f    A Saturno: %.0f    %s", static_cast<double>(hole), static_cast<double>(saturn), shape);
}

std::vector<ScenarioLabel> SaturnWormhole::labels() const {
    std::vector<ScenarioLabel> labels{{"Agujero de gusano", center_, radius_}};
    if (!otherSide_) {
        labels.push_back({"Saturno", saturnCenter(), kSaturnRadius});
        labels.push_back({"Nave en anillo", ringCenter(), RingShip::reach()});
    }
    return labels;
}

std::vector<ScenarioReadout> SaturnWormhole::readouts() const {
    if (otherSide_) return {};
    const float gap = std::max(ring_.distance(fromRing()), 0.0f) * config::kMetersPerUnit;
    return {{"Nave en anillo", TextFormat("a %.0f m", static_cast<double>(gap))},
            {"Una vuelta", TextFormat("%.1f s", static_cast<double>(RingShip::kPeriod))},
            {"Gravedad simulada", TextFormat("%.2f g", static_cast<double>(ring_.gravity()))}};
}

Vector3 SaturnWormhole::sunHere() const {
    return otherSide_ ? Vector3Normalize(config::kSunDirection) : toHere(kSun);
}

void SaturnWormhole::drawPlace(const Camera3D& view) {
    const Skybox& here = otherSide_ ? skies_.other() : skies_.home();
    if (!lens_.ready()) {  // sin el shader queda el cielo
        here.draw(view, !otherSide_, 1.0f);
    } else {
        const Skybox& there = otherSide_ ? skies_.home() : skies_.other();
        const Vector3 toCenter = (center_ - wormholeEye(ship_.position(), view.position, center_, radius_)) / radius_;
        lens_.set("toCenter", toCenter);
        lens_.set("depth", depthAt(Vector3Length(toCenter)));
        lens_.set("tunnel", halfLength_ / radius_);
        lens_.set("frameX", frame_[0]);
        lens_.set("frameY", frame_[1]);
        lens_.set("frameZ", frame_[2]);
        lens_.set("home", otherSide_ ? 0 : 1);
        const Vector3 saturn = saturn_ / radius_;
        lens_.set("saturn", Vector4{saturn.x, saturn.y, saturn.z, kSaturnRadius / radius_});
        lens_.set("axis", kAxis);
        lens_.set("sun", kSun);
        lens_.set("turn", std::fmod(time() * 2.0f * PI / kSpinPeriod, 2.0f * PI));
        lens_.setCubemaps(here.texture(), there.texture());
        drawLensScreen(lens_, screen_, view, radius_);
    }
    if (!otherSide_) {
        // Al entrar en la garganta se desvanece: desde el otro universo no se dibuja.
        const float near = Vector3Distance(ship_.position(), center_) / radius_;
        const Vector3 frame[3] = {toHere(kRingFrame[0]), toHere(kRingFrame[1]), toHere(kRingFrame[2])};
        const Vector3 ring = ringCenter();
        ring_.draw(ring, frame, {toHere(kSun), Vector3Normalize(saturnCenter() - ring)}, view.position, time(),
                   Clamp((near - 1.1f) / 0.6f, 0.0f, 1.0f));
    }
    // En el túnel no hay estrellas sueltas: se apagan al entrar por la boca.
    const float tunnel = halfLength_ / radius_;
    const float inside = tunnel - depthAt(Vector3Distance(ship_.position(), center_) / radius_);
    const float shown = 1.0f - Clamp(inside + 0.5f, 0.0f, 1.0f) * std::min(tunnel, 1.0f);
    if (shown > 0.0f) stars_.draw(view, ship_.forward() * (warp() * config::kNearStarStreak), shown, {});
}

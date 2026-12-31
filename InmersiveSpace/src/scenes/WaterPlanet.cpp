#include "scenes/WaterPlanet.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"
#include "world/GravityLens.h"

namespace {

const Vector3 kSun = Vector3Normalize({0.30f, 0.24f, -0.92f});
constexpr float kStartHeight = 38.0f;
constexpr float kFirstGiant = 7000.0f;   // distancia de la primera ola al llegar
constexpr float kWarnDistance = 5600.0f;
constexpr float kFloat = 2.4f;           // distancia de la nave al agua cuando la roza
constexpr float kReach = 90.0f;          // altura sobre la ola hasta la que arrastra
constexpr float kCeiling = 2400.0f;      // más arriba ya no se distingue el mar
constexpr double kEarthPace = 7.0 * 365.25 * 24.0;  // una hora aquí son 7 años allí
constexpr Color kSpray{200, 225, 235, 200};

double kilometers(float units) {
    return static_cast<double>(units * config::kMetersPerUnit) / 1000.0;
}

}  // namespace

WaterPlanet::WaterPlanet(const ScenarioResources& resources)
    : FlightScenario(resources),
      ocean_(config::kSeed + 11),
      screen_(GenMeshPlane(2.0f, 2.0f, 1, 1)),
      sky_("lens", "watersky") {
    placeShip({0.0f, kStartHeight, 0.0f}, 0.0f, 0.0f);
    ocean_.placeGiant(ship_.position(), kFirstGiant);
    lastAhead_ = kFirstGiant;
}

WaterPlanet::~WaterPlanet() {
    UnloadMesh(screen_);
}

void WaterPlanet::steer(const InputState& input, float dt) {
    InputState steering = input;
    steering.freeFall = false;  // los motores siempre sostienen la nave
    ship_.update(steering, calm(), dt);
}

void WaterPlanet::updatePlace(const InputState&, float dt) {
    ocean_.update(dt);
    splashDelay_ -= dt;
    dragged_ -= dt;
    passed_ -= dt;
    const float surface = ocean_.heightAt(ship_.position());
    rideGiant(surface, dt);
    touchWater(ocean_.heightAt(ship_.position()), dt);
    const float high = ship_.position().y - ocean_.level() - kCeiling;
    if (high > 0.0f) ship_.shift({0.0f, -high * (1.0f - std::exp(-4.0f * dt)), 0.0f});
    warn();
}

void WaterPlanet::rideGiant(float surface, float dt) {
    const float swell = ocean_.swellAt(ship_.position());
    const float above = ship_.position().y - surface;
    const float grip = Clamp(swell * 1.6f - 0.15f, 0.0f, 1.0f) * Clamp(1.0f - (above - kFloat) / kReach, 0.0f, 1.0f);
    if (grip < 0.05f) return;
    // Empuja con la ola, sin llegar a su velocidad: al final pasa por debajo.
    ship_.shift(ocean_.giantDirection() * (Ocean::kGiantSpeed * 0.8f * grip * dt));
    shake(grip * dt * 2.2f);
    if (dragged_ <= 0.0f) play(SoundCue::Explosion, 0.35f + 0.3f * grip);
    dragged_ = 0.6f;
}

void WaterPlanet::touchWater(float surface, float dt) {
    const float above = ship_.position().y - surface;
    const Vector3 contact{ship_.position().x, surface + 0.4f, ship_.position().z};
    if (above < 9.0f && ship_.speed() > 15.0f) {  // estela
        const float power = (1.0f - above / 9.0f) * ship_.speed() / config::kCruiseSpeed;
        const Vector3 side = Vector3Normalize(Vector3CrossProduct(ship_.forward(), {0.0f, 1.0f, 0.0f}));
        for (const float wing : {-1.0f, 1.0f}) {
            particles().exhaust(contact + side * (wing * 2.2f) - ship_.forward() * 2.0f,
                                side * (wing * 9.0f * power) + Vector3{0.0f, 11.0f * power, 0.0f} + ship_.velocity() * 0.35f,
                                0.5f + 0.5f * power, kSpray);
        }
    }
    if (above >= kFloat) return;
    const float impact = -ship_.velocity().y;
    // Nunca queda bajo el agua; el resto de la subida es suave.
    const float lift = std::max(0.3f - above, 0.0f);
    ship_.shift({0.0f, lift + (kFloat - above - lift) * (1.0f - std::exp(-9.0f * dt)), 0.0f});
    if (impact < 12.0f || splashDelay_ > 0.0f) return;
    splashDelay_ = 0.7f;
    particles().explode(contact, 4.0f, 40, kSpray);
    play(SoundCue::Crash, 0.35f);
    shake(0.35f);
    ship_.bounce({0.0f, 1.0f, 0.0f}, config::kKnockSpeed);
}

const char* WaterPlanet::giantBearing() const {
    const Vector3 from = Vector3Negate(ocean_.giantDirection());
    const Vector3 ahead = ship_.forward();
    const float front = from.x * ahead.x + from.z * ahead.z;
    const float right = from.z * ahead.x - from.x * ahead.z;
    if (std::fabs(right) > std::fabs(front)) return right > 0.0f ? "por la derecha" : "por la izquierda";
    return front > 0.0f ? "de frente" : "por detrás";
}

void WaterPlanet::warn() {
    const float ahead = ocean_.giantAhead(ship_.position());
    if (lastAhead_ > 0.0f && ahead <= 0.0f && lastAhead_ < kWarnDistance) passed_ = config::kMessageTime;
    if (lastAhead_ > kWarnDistance && ahead <= kWarnDistance && ahead > 0.0f) play(SoundCue::Portal, 0.6f);
    lastAhead_ = ahead;

    message_.clear();
    const float altitude = ship_.position().y - ocean_.level();
    if (dragged_ > 0.0f) {
        message_ = "¡La ola te arrastra! Sube para librarte de ella.";
    } else if (ahead > 0.0f && ahead < kWarnDistance) {
        const Vector3 direction = ocean_.giantDirection();
        const float closing = Ocean::kGiantSpeed - Vector3DotProduct(ship_.velocity(), direction);
        const float seconds = ahead / std::max(closing, 1.0f);
        if (closing < 5.0f) {
            message_ = TextFormat("Le ganas terreno a la ola gigante: está a %.1f km.", kilometers(ahead));
        } else if (altitude > Ocean::kGiantHeight * 1.15f + kReach) {
            message_ = TextFormat("La ola gigante pasará por debajo en %.0f s.", static_cast<double>(seconds));
        } else {
            message_ = TextFormat("¡Ola gigante %s! Llega en %.0f s: sube o huye.", giantBearing(), static_cast<double>(seconds));
        }
    } else if (passed_ > 0.0f) {
        message_ = "La ola pasó. Vendrá otra.";
    }
}

double WaterPlanet::earthPace() const {
    return kEarthPace;
}

std::string WaterPlanet::status() const {
    const float height = ship_.position().y - ocean_.heightAt(ship_.position());
    float ahead = ocean_.giantAhead(ship_.position());
    if (ahead < 0.0f) ahead += Ocean::kGiantSpacing;
    return TextFormat("Sobre el agua: %.0f m    Ola gigante: %.1f km de alto, a %.1f km", kilometers(std::max(height, 0.0f)) * 1000.0,
                      kilometers(ocean_.giantHeightNear(ship_.position())), kilometers(ahead));
}

void WaterPlanet::travel(float warp, float dt) {
    FlightScenario::travel(warp, dt);
    const Vector3 ahead = ship_.forward();
    ocean_.update(dt);
    ocean_.slide(Vector3{ahead.x, 0.0f, ahead.z} * (-warp * config::kTravelStarSpeed * dt));
    ocean_.placeGiant(ship_.position(), kFirstGiant);  // la primera ola no llega durante el salto
}

Vector3 WaterPlanet::lightDirection() const {
    // El sol está al frente: se corre hacia la cámara para no ver la nave a contraluz.
    return Vector3Normalize(kSun * 0.6f + Vector3{0.0f, 0.9f, 0.0f} - ship_.forward() * 0.7f);
}

void WaterPlanet::drawPlace(const Camera3D& view) {
    if (sky_.ready()) {
        sky_.set("sun", kSun);
        sky_.set("time", time());
        drawLensScreen(sky_, screen_, view, 1.0f);
    }
    ocean_.draw(view, kSun, time());
}

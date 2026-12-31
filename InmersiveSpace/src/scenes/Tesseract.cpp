#include "scenes/Tesseract.h"

#include <cmath>
#include <iterator>

#include "core/Config.h"
#include "raymath.h"
#include "world/GravityLens.h"

namespace {

struct Pace {
    const char* name;
    const char* message;
    double hours;    // de calendario por segundo
    double seconds;  // de movimiento por segundo
};
constexpr Pace kPaces[] = {
    {"normal", "El tiempo corre: un minuto por segundo.", 1.0 / 60.0, 1.0},
    {"rápido", "El tiempo se acelera: una hora por segundo.", 1.0, 1.6},
    {"detenido", "El tiempo se detuvo. Solo te mueves tú.", 0.0, 0.0},
    {"al revés", "El tiempo retrocede.", -1.0, -1.6},
};

}  // namespace

Tesseract::Tesseract(const ScenarioResources& resources)
    : FlightScenario(resources), screen_(GenMeshPlane(2.0f, 2.0f, 1, 1)), abyss_("lens", "abyss") {
    // Entre cuatro habitaciones, mirando a lo largo de un pasillo.
    placeShip(TimeGrid::kSpacing * Vector3{0.5f, 0.5f, 0.75f}, 0.35f, -0.12f);
    cell_ = grid_.cellAt(ship_.position());
    message_ = "Cada habitación es la misma en otro instante. Vuela en cualquier dirección.";
    messageTime_ = config::kMessageTime * 1.6f;
}

Tesseract::~Tesseract() {
    UnloadMesh(screen_);
}

void Tesseract::steer(const InputState& input, float dt) {
    InputState steering = input;
    steering.freeFall = false;  // aquí no hay gravedad
    ship_.update(steering, calm(), dt);
}

void Tesseract::updatePlace(const InputState& input, float dt) {
    messageTime_ -= dt;
    if (messageTime_ <= 0.0f) message_.clear();
    if (input.action) {
        pace_ = (pace_ + 1) % static_cast<int>(std::size(kPaces));
        message_ = kPaces[pace_].message;
        messageTime_ = config::kMessageTime * 0.6f;
        play(SoundCue::Portal, 0.35f);
    }
    grid_.update(kPaces[pace_].hours * static_cast<double>(dt), kPaces[pace_].seconds * static_cast<double>(dt));
    const TimeGrid::Cell cell = grid_.cellAt(ship_.position());
    if (!(cell == cell_)) play(SoundCue::Click, 0.25f);
    cell_ = cell;
}

void Tesseract::travel(float warp, float dt) {
    FlightScenario::travel(warp, dt);
    grid_.update(0.0, static_cast<double>(dt));
    grid_.shift(ship_.forward() * (-warp * config::kTravelStarSpeed * 0.4f * dt));
    cell_ = grid_.cellAt(ship_.position());
}

std::string Tesseract::status() const {
    const double hours = grid_.hoursAt(cell_);
    const double day = std::floor(hours / 24.0);
    const int minutes = static_cast<int>(std::floor((hours - day * 24.0) * 60.0));
    return TextFormat("Día %.0f, %02i:%02i    Tiempo: %s", day + 1.0, minutes / 60, minutes % 60, kPaces[pace_].name);
}

Vector3 Tesseract::lightDirection() const {
    return Vector3Normalize(Vector3{0.2f, 1.0f, 0.1f} - ship_.forward() * 0.8f);
}

void Tesseract::drawPlace(const Camera3D& view) {
    if (abyss_.ready()) drawLensScreen(abyss_, screen_, view, 1.0f);
    grid_.draw(view);
}

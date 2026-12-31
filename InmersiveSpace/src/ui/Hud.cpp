#include "ui/Hud.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"

namespace {

constexpr Color kText{235, 240, 250, 255};
constexpr Color kMuted{160, 172, 198, 255};
constexpr Color kPanel{10, 14, 28, 150};
constexpr Color kSpeed{110, 190, 255, 255};
constexpr Color kTurbo{255, 175, 80, 255};
constexpr Color kGood{110, 225, 150, 255};
constexpr Color kBad{255, 95, 85, 255};
constexpr float kRadarRadius = 78.0f;

// Punto delante de la cámara; GetWorldToScreen también proyecta los de atrás.
bool inFront(Vector3 point, const Camera3D& camera) {
    return Vector3DotProduct(point - camera.position, camera.target - camera.position) > 0.0f;
}

}  // namespace

void Hud::draw(const Simulation& simulation, const Destination& place, bool muted) const {
    const float width = static_cast<float>(GetScreenWidth());
    if (simulation.veil() > 0.0f) DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, simulation.veil()));
    drawLabels(simulation);
    drawAim(simulation.aimPoint(), simulation.camera());
    // La velocidad con la que se mantendría en órbita a esta distancia.
    const Pull& pull = simulation.pull();
    if (simulation.gravitySuspended()) {
        drawGauges(simulation.ship(), simulation.hull(), "Sin gravedad", kTurbo);
    } else {
        drawGauges(simulation.ship(), simulation.hull(),
                   pull.main != nullptr ? TextFormat("Órbita: %.0f", static_cast<double>(pull.circularSpeed)) : "", kText);
    }
    drawRadar(simulation);

    const char* status = "";
    if (simulation.scene().isFree()) {
        status = TextFormat("Asteroides destruidos: %d", simulation.destroyed());
    } else if (simulation.gravitySuspended()) {
        status = TextFormat("Al centro: %.2f radios", static_cast<double>(simulation.holeDistance()));
    } else {
        const float distance = Vector3Distance(simulation.ship().position(), simulation.scene().center());
        status = TextFormat("Al centro: %.0f", static_cast<double>(distance));
    }
    drawFrame(place, status, "F: caída libre    M: destinos    N: sonido    Esc: pausa", muted);

    if (simulation.insideHorizon()) {
        const char* license = "Licencia de juego: en la realidad, desde aquí nada puede salir.";
        const float licenseWidth = fonts_.width(license, 17.0f);
        DrawRectangleRounded({(width - licenseWidth) / 2.0f - 16.0f, 8.0f, licenseWidth + 32.0f, 56.0f}, 0.25f, 8, kPanel);
        fonts_.drawCentered("DENTRO DEL HORIZONTE", width / 2.0f, 12.0f, 23.0f, kTurbo, true);
        fonts_.drawCentered(license, width / 2.0f, 39.0f, 17.0f, kText);
        const Ship& ship = simulation.ship();
        const Vector3 inward = Vector3Normalize(simulation.scene().center() - ship.position());
        if (simulation.holeDistance() < 0.5f && Vector3DotProduct(ship.forward(), inward) > 0.3f) {
            fonts_.drawCentered("De frente no llega luz: date la vuelta para ver el cielo.", width / 2.0f, 152.0f, 19.0f, kTurbo);
        }
    }
    if (simulation.shipStretch() > 1.05f) {
        const bool danger = simulation.shipStretch() > 1.0f + config::kShipSoftness;
        const char* tide = TextFormat("Marea: la nave se estira %.1f veces", static_cast<double>(simulation.shipStretch()));
        fonts_.drawCentered(tide, width / 2.0f, 122.0f, 21.0f, danger ? kBad : kTurbo, true);
    }
    drawMessage(simulation.message().c_str());
    if (simulation.crashFlash() > 0.0f) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(RED, 0.3f * simulation.crashFlash()));
    }
}

void Hud::draw(const Scenario& scenario, const Destination& place, bool muted) const {
    for (const ScenarioLabel& label : scenario.labels()) drawLabel(label.text, label.position, label.radius, scenario.camera());
    if (const auto target = scenario.aim()) drawAim(*target, scenario.camera());
    if (scenario.piloting()) drawGauges(scenario.ship(), scenario.hull(), "", kText);
    drawFrame(place, scenario.status().c_str(), scenario.help(), muted);
    drawReadouts(scenario.readouts());
    scenario.drawInstruments(fonts_);
    drawMessage(scenario.message().c_str(), 104.0f);  // bajo el panel, que aquí puede ser ancho
}

void Hud::drawClock(const MissionClock& clock) const {
    drawReadouts({{"En la nave", MissionClock::describe(clock.ship())}, {"En la Tierra", MissionClock::describe(clock.earth())}});
}

void Hud::drawReadouts(const std::vector<ScenarioReadout>& rows) const {
    if (rows.empty()) return;
    const float height = 14.0f + 31.0f * static_cast<float>(rows.size());
    const Rectangle area{static_cast<float>(GetScreenWidth()) - 322.0f, static_cast<float>(GetScreenHeight()) - 22.0f - height, 300.0f, height};
    DrawRectangleRounded(area, 12.0f / height, 8, kPanel);
    float y = area.y + 12.0f;
    for (const ScenarioReadout& row : rows) {
        const Color color = &row == &rows.back() ? kTurbo : kText;
        fonts_.draw(row.label, area.x + 16.0f, y, 17.0f, kMuted);
        fonts_.draw(row.value.c_str(), area.x + 284.0f - fonts_.width(row.value.c_str(), 21.0f, true), y - 2.0f, 21.0f, color, true);
        y += 31.0f;
    }
}

void Hud::drawFrame(const Destination& place, const char* status, const char* help, bool muted) const {
    const float width = static_cast<float>(GetScreenWidth());
    const float height = static_cast<float>(GetScreenHeight());
    const float nameWidth = std::max({fonts_.width(place.name.c_str(), 28.0f, true), fonts_.width(status, 17.0f), 210.0f});
    DrawRectangleRounded({10.0f, 8.0f, nameWidth + 26.0f, 88.0f}, 0.14f, 8, kPanel);
    fonts_.draw(place.name.c_str(), 22.0f, 14.0f, 28.0f, kText, true);
    fonts_.draw(place.category.c_str(), 22.0f, 45.0f, 17.0f, kMuted);
    fonts_.draw(status, 22.0f, 70.0f, 17.0f, kMuted);

    const char* corner = TextFormat("%s%d FPS", muted ? "Silencio    " : "", GetFPS());
    const float cornerWidth = fonts_.width(corner, 17.0f);
    DrawRectangleRounded({width - cornerWidth - 34.0f, 8.0f, cornerWidth + 24.0f, 30.0f}, 0.3f, 8, kPanel);
    fonts_.draw(corner, width - 22.0f - cornerWidth, 14.0f, 17.0f, kMuted);

    const float helpWidth = fonts_.width(help, 16.0f);
    DrawRectangleRounded({(width - helpWidth) / 2.0f - 12.0f, height - 37.0f, helpWidth + 24.0f, 29.0f}, 0.3f, 8, kPanel);
    fonts_.drawCentered(help, width / 2.0f, height - 32.0f, 16.0f, Fade(kMuted, 0.8f));
}

void Hud::drawMessage(const char* message, float top) const {
    if (message[0] == '\0') return;
    const float width = static_cast<float>(GetScreenWidth());
    const float textWidth = fonts_.width(message, 20.0f);
    DrawRectangleRounded({(width - textWidth) / 2.0f - 18.0f, top, textWidth + 36.0f, 40.0f}, 0.4f, 8, Fade(BLACK, 0.65f));
    fonts_.drawCentered(message, width / 2.0f, top + 10.0f, 20.0f, kText);
}

void Hud::drawLabels(const Simulation& simulation) const {
    const Camera3D& camera = simulation.camera();
    const Scene& scene = simulation.scene();
    for (const Body& body : scene.bodies()) {
        if (body.name.empty()) continue;
        drawLabel(body.name.c_str(), scene.seenPosition(body, camera.position), body.radius, camera);
    }
}

void Hud::drawLabel(const char* text, Vector3 center, float radius, const Camera3D& camera) const {
    if (!inFront(center, camera) || Vector3Distance(center, camera.position) < radius * 2.5f) return;
    const Vector2 screen = GetWorldToScreen(center + camera.up * (radius * 1.15f), camera);
    fonts_.drawCentered(text, screen.x, screen.y - 24.0f, 17.0f, Fade(kText, 0.8f));
}

void Hud::drawAim(Vector3 target, const Camera3D& camera) const {
    // Marca adónde van los disparos, no el centro de la pantalla.
    const Vector2 aim = GetWorldToScreen(target, camera);
    const Color color = Fade(kGood, 0.85f);
    DrawRing(aim, 12.0f, 13.5f, 0.0f, 360.0f, 32, Fade(kGood, 0.45f));
    for (const Vector2 d : {Vector2{1.0f, 0.0f}, Vector2{-1.0f, 0.0f}, Vector2{0.0f, 1.0f}, Vector2{0.0f, -1.0f}}) {
        DrawLineEx({aim.x + d.x * 10.0f, aim.y + d.y * 10.0f}, {aim.x + d.x * 19.0f, aim.y + d.y * 19.0f}, 2.0f, color);
    }
    DrawCircleV(aim, 1.8f, color);
}

void Hud::drawGauges(const Ship& ship, float hull, const char* note, Color noteColor) const {
    const float height = static_cast<float>(GetScreenHeight());
    const Rectangle area{22.0f, height - 148.0f, 268.0f, 126.0f};
    DrawRectangleRounded(area, 0.11f, 8, kPanel);
    const auto bar = [](float x, float y, float fraction, Color color) {
        DrawRectangleRounded({x, y, 236.0f, 8.0f}, 1.0f, 6, Fade(WHITE, 0.12f));
        const float filled = 236.0f * std::clamp(fraction, 0.0f, 1.0f);
        if (filled > 1.0f) DrawRectangleRounded({x, y, std::max(filled, 8.0f), 8.0f}, 1.0f, 6, color);
    };
    const auto row = [&](float y, const char* label, const char* value) {
        fonts_.draw(label, area.x + 16.0f, y, 17.0f, kMuted);
        fonts_.draw(value, area.x + 252.0f - fonts_.width(value, 19.0f, true), y - 1.0f, 19.0f, kText, true);
    };

    const float speed = Vector3Length(ship.velocity());
    const bool turbo = ship.speed() > config::kCruiseSpeed + 1.0f;
    row(area.y + 9.0f, turbo ? "Velocidad (turbo)" : "Velocidad", TextFormat("%.0f", static_cast<double>(speed)));
    bar(area.x + 16.0f, area.y + 33.0f, speed / config::kTurboSpeed, turbo ? kTurbo : kSpeed);

    const float health = hull / config::kMaxHull;
    row(area.y + 52.0f, "Blindaje", TextFormat("%.0f %%", static_cast<double>(health * 100.0f)));
    bar(area.x + 16.0f, area.y + 76.0f, health, ColorLerp(kBad, kGood, std::clamp(health * 1.4f - 0.3f, 0.0f, 1.0f)));

    const bool falling = ship.mode() == FlightMode::FreeFall;
    const char* mode = falling ? "Caída libre" : ship.mode() == FlightMode::Anchored ? "Anclada" : "Con motor";
    fonts_.draw(mode, area.x + 16.0f, area.y + 96.0f, 17.0f, falling ? kSpeed : kMuted, falling);
    fonts_.draw(note, area.x + 252.0f - fonts_.width(note, 17.0f), area.y + 96.0f, 17.0f, noteColor);
}

void Hud::drawRadar(const Simulation& simulation) const {
    const Vector2 center{static_cast<float>(GetScreenWidth()) - 22.0f - kRadarRadius,
                         static_cast<float>(GetScreenHeight()) - 22.0f - kRadarRadius};
    DrawCircleV(center, kRadarRadius, kPanel);
    for (const float r : {0.5f, 1.0f}) {
        DrawRing(center, kRadarRadius * r - 1.0f, kRadarRadius * r, 0.0f, 360.0f, 48, Fade(kSpeed, 0.35f));
    }
    // Cono de visión.
    const float half = config::kCameraFov * 0.85f;
    DrawCircleSector(center, kRadarRadius - 2.0f, -90.0f - half / 1.2f, -90.0f + half / 1.2f, 24, Fade(kSpeed, 0.07f));

    const Ship& ship = simulation.ship();
    const Quaternion toShip = QuaternionInvert(ship.orientation());
    const float range = simulation.radarRange();
    const auto plot = [&](Vector3 position, float size, Color color) {
        const Vector3 local = Vector3RotateByQuaternion(position - ship.position(), toShip);
        const float flat = std::sqrt(local.x * local.x + local.z * local.z);
        // Raíz cuadrada: da más espacio a lo cercano.
        const float distance = std::min(std::sqrt(Vector3Length(local) / range), 1.0f);
        const float reach = (kRadarRadius - 5.0f) * distance / std::max(flat, 0.001f);
        const Vector2 point{center.x + local.x * reach, center.y + local.z * reach};
        // Más claro arriba del plano de la nave, más oscuro debajo.
        const float height = std::clamp(local.y / std::max(Vector3Length(local), 0.001f), -1.0f, 1.0f);
        DrawCircleV(point, size, ColorBrightness(color, height * 0.45f));
    };
    const Pull& pull = simulation.pull();
    const float strength = Vector3Length(pull.acceleration);
    if (strength > 0.05f) {
        // Hacia dónde tira la gravedad; más larga cuanto más fuerte.
        const Vector3 local = Vector3RotateByQuaternion(pull.acceleration, toShip) * (1.0f / strength);
        const float length = 10.0f + 34.0f * std::min(std::sqrt(strength / 40.0f), 1.0f);
        DrawLineEx(center, {center.x + local.x * length, center.y + local.z * length}, 2.0f, Fade(kTurbo, 0.9f));
    }
    for (const RadarContact& contact : simulation.contacts()) {
        plot(contact.position, contact.size, contact.color);
    }
    DrawTriangle({center.x, center.y - 6.0f}, {center.x - 4.0f, center.y + 5.0f}, {center.x + 4.0f, center.y + 5.0f}, kText);
}

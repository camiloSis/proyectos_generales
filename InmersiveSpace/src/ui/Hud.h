#pragma once

#include "core/Simulation.h"
#include "scenes/Scenario.h"
#include "systems/MissionClock.h"
#include "ui/Fonts.h"
#include "world/Destination.h"

// Instrumentos de vuelo: velocidad, blindaje, mira, radar y nombres.
class Hud {
public:
    explicit Hud(const Fonts& fonts) : fonts_(fonts) {}
    void draw(const Simulation& simulation, const Destination& place, bool muted) const;
    void draw(const Scenario& scenario, const Destination& place, bool muted) const;
    // Tiempo a bordo y en la Tierra, donde no pasan al mismo ritmo.
    void drawClock(const MissionClock& clock) const;

private:
    void drawLabels(const Simulation& simulation) const;
    // El nombre va sobre el cuerpo; muy cerca estorba.
    void drawLabel(const char* text, Vector3 center, float radius, const Camera3D& camera) const;
    // La última fila se destaca.
    void drawReadouts(const std::vector<ScenarioReadout>& rows) const;
    // Lo común a todos los lugares.
    void drawFrame(const Destination& place, const char* status, const char* help, bool muted) const;
    void drawMessage(const char* message, float top = 70.0f) const;
    void drawAim(Vector3 target, const Camera3D& camera) const;
    // note: dato a la derecha del modo de vuelo; puede ir vacío.
    void drawGauges(const Ship& ship, float hull, const char* note, Color noteColor) const;
    void drawRadar(const Simulation& simulation) const;

    const Fonts& fonts_;
};

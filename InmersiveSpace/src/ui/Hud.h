#pragma once

#include "core/Simulation.h"
#include "ui/Fonts.h"
#include "world/Destination.h"

// Instrumentos de vuelo: velocidad, blindaje, mira, radar y nombres.
class Hud {
public:
    explicit Hud(const Fonts& fonts) : fonts_(fonts) {}
    void draw(const Simulation& simulation, const Destination& place, bool muted) const;

private:
    void drawLabels(const Simulation& simulation) const;
    void drawAim(const Simulation& simulation) const;
    void drawGauges(const Simulation& simulation) const;
    void drawRadar(const Simulation& simulation) const;

    const Fonts& fonts_;
};

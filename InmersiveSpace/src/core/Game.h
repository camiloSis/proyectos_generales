#pragma once

#include <memory>
#include <vector>

#include "core/Input.h"
#include "core/Simulation.h"
#include "core/Window.h"
#include "scenes/Scenario.h"
#include "systems/Audio.h"
#include "systems/FrameBudget.h"
#include "systems/MissionClock.h"
#include "systems/PostProcess.h"
#include "ui/DestinationMenu.h"
#include "ui/Fonts.h"
#include "ui/Hud.h"
#include "world/Destination.h"

// Bucle principal: conecta ventana, entrada, menús y partida.
class Game {
public:
    Game();
    void run();

private:
    enum class State { Flying, Paused, Menu, Traveling };

    void update(float dt);
    void updatePause();
    void updateMenu();
    void updateTravel(float dt);
    void arrive(const Destination& place);
    void adaptResolution();
    void updateAudio(float dt);
    void enter(State state);
    void draw();
    void drawPause() const;
    void drawTravel() const;

    Window window_;  // primero: los demás miembros cargan recursos en la GPU
    Fonts fonts_;
    Audio audio_;
    PostProcess effects_;
    FrameBudget budget_{static_cast<int>(std::size(config::kRenderScales))};
    Hud hud_;
    std::vector<Destination> destinations_;
    DestinationMenu menu_;
    Input input_;
    Simulation simulation_;
    MissionClock clock_;
    std::unique_ptr<Scenario> scenario_;  // si no es nulo, reemplaza a la simulación
    State state_ = State::Flying;
    int current_ = 0;  // destino donde está la nave
    int next_ = 0;     // destino del salto en curso
    float travelTime_ = 0.0f;
    bool arrived_ = false;
    bool quit_ = false;
};

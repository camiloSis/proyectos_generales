#include "core/Game.h"

#include <algorithm>
#include <cmath>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "raylib.h"

namespace {

constexpr Color kText{235, 240, 250, 255};
constexpr Color kMuted{160, 172, 198, 255};

}  // namespace

Game::Game()
    : hud_(fonts_),
      destinations_(loadDestinations(assets::path("destinos.json"))),
      menu_(destinations_, fonts_),
      simulation_(config::kSeed) {
    enter(State::Flying);
}

void Game::run() {
    while (!quit_ && !WindowShouldClose()) {
        const float dt = std::min(GetFrameTime(), config::kMaxFrameTime);
        update(dt);
        updateAudio(dt);
        adaptResolution();
        draw();
    }
}

void Game::enter(State state) {
    state_ = state;
    if (state == State::Paused || state == State::Menu) {
        input_.releaseMouse();
    } else {
        input_.captureMouse();
    }
}

void Game::update(float dt) {
    switch (state_) {
        case State::Flying:
            clock_.advance(static_cast<double>(dt), scenario_ ? scenario_->earthPace() : 1.0);
            if (scenario_) {
                scenario_->update(input_.poll(), dt);
            } else {
                simulation_.update(input_.poll(), dt);
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                enter(State::Paused);
            } else if (IsKeyPressed(KEY_M)) {
                menu_.open(current_);
                enter(State::Menu);
            }
            break;
        case State::Paused: updatePause(); break;
        case State::Menu: updateMenu(); break;
        case State::Traveling: updateTravel(dt); break;
    }
}

void Game::adaptResolution() {
    // Sin el foco, el escritorio puede frenar la ventana a propósito.
    if (!IsWindowFocused()) return;
    // En pantallas de menos de 60 Hz no se puede ir más rápido que la pantalla.
    const int refresh = GetMonitorRefreshRate(GetCurrentMonitor());
    const int rate = refresh > 0 ? std::min(refresh, config::kTargetFps) : config::kTargetFps;
    effects_.setLevel(budget_.update(GetFrameTime(), 1.0f / static_cast<float>(rate)));
}

void Game::updateAudio(float dt) {
    // En el menú, la N se escribe en el buscador.
    if (state_ != State::Menu && IsKeyPressed(KEY_N)) audio_.toggleMute();
    for (const SoundEvent& event : simulation_.sounds()) audio_.play(event);
    simulation_.clearSounds();
    if (scenario_) {
        for (const SoundEvent& event : scenario_->sounds()) audio_.play(event);
        scenario_->clearSounds();
    }
    const bool running = state_ == State::Flying || state_ == State::Traveling;
    audio_.update((scenario_ ? scenario_->ship() : simulation_.ship()).speed() / config::kTurboSpeed, running, dt);
}

void Game::updatePause() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        enter(State::Flying);
    } else if (IsKeyPressed(KEY_M)) {
        menu_.open(current_);
        enter(State::Menu);
    } else if (IsKeyPressed(KEY_Q)) {
        quit_ = true;
    }
}

void Game::updateMenu() {
    const int before = menu_.selected();
    const DestinationMenu::Action action = menu_.update();
    if (menu_.selected() != before) audio_.play({SoundCue::Click, 0.35f});
    if (action == DestinationMenu::Action::Close) {
        enter(State::Flying);
    } else if (action == DestinationMenu::Action::Travel) {
        next_ = menu_.selected();
        travelTime_ = 0.0f;
        arrived_ = false;
        audio_.play({SoundCue::Travel, 0.8f});
        enter(State::Traveling);
    }
}

void Game::arrive(const Destination& place) {
    scenario_.reset();  // libera el anterior antes de cargar el siguiente
    scenario_ = makeScenario(place.scene, simulation_.shared());
    if (!scenario_) simulation_.arrive(place);
}

void Game::updateTravel(float dt) {
    travelTime_ += dt;
    const float half = config::kTravelTime / 2.0f;
    if (!arrived_ && travelTime_ >= half) {
        // Lo tapa el destello: el cambio no se ve.
        arrive(destinations_[static_cast<std::size_t>(next_)]);
        current_ = next_;
        arrived_ = true;
    }
    const float progress = std::clamp(1.0f - std::fabs(travelTime_ - half) / half, 0.0f, 1.0f);
    const auto advance = [this](float warp, float step) {
        if (scenario_) {
            scenario_->travel(warp, step);
        } else {
            simulation_.updateTravel(warp, step);
        }
    };
    advance(progress * progress, dt);
    if (travelTime_ >= config::kTravelTime) {
        advance(0.0f, 0.0f);
        enter(State::Flying);
    }
}

void Game::draw() {
    BeginDrawing();
    effects_.begin(config::kBackground);
    if (scenario_) {
        scenario_->draw();
    } else {
        simulation_.draw();
    }
    effects_.end();
    const Destination& place = destinations_[static_cast<std::size_t>(current_)];
    const auto instruments = [&] {
        if (scenario_) {
            hud_.draw(*scenario_, place, audio_.muted());
            if (scenario_->earthPace() > 1.0) hud_.drawClock(clock_);
        } else {
            hud_.draw(simulation_, place, audio_.muted());
        }
    };
    switch (state_) {
        case State::Flying: instruments(); break;
        case State::Paused:
            instruments();
            drawPause();
            break;
        case State::Menu: menu_.draw(); break;
        case State::Traveling: drawTravel(); break;
    }
    EndDrawing();
}

void Game::drawPause() const {
    const float centerX = static_cast<float>(GetScreenWidth()) / 2.0f;
    const float centerY = static_cast<float>(GetScreenHeight()) / 2.0f;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.6f));
    fonts_.drawCentered("Pausa", centerX, centerY - 70.0f, 54.0f, kText, true);
    fonts_.drawCentered("Esc: continuar      M: destinos      N: sonido      Q: salir", centerX, centerY + 10.0f, 21.0f, kMuted);
    if (clock_.lost() < 1.0) return;
    const std::string lost = "En la Tierra han pasado " + MissionClock::describe(clock_.earth()) + "; a bordo, " +
                             MissionClock::describe(clock_.ship()) + ".";
    fonts_.drawCentered(lost.c_str(), centerX, centerY + 60.0f, 21.0f, kText);
}

void Game::drawTravel() const {
    const float half = config::kTravelTime / 2.0f;
    const float centerX = static_cast<float>(GetScreenWidth()) / 2.0f;
    const Destination& target = destinations_[static_cast<std::size_t>(next_)];
    fonts_.drawCentered(arrived_ ? "Llegando a" : "Viajando a", centerX, 60.0f, 20.0f, kMuted);
    fonts_.drawCentered(target.name.c_str(), centerX, 84.0f, 38.0f, kText, true);

    const float flash = std::clamp(1.0f - std::fabs(travelTime_ - half) / 0.4f, 0.0f, 1.0f);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade({225, 235, 255, 255}, flash));
}

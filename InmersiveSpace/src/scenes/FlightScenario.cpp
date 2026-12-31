#include "scenes/FlightScenario.h"

#include "core/Config.h"
#include "entities/ShipModel.h"
#include "raymath.h"
#include "world/BodyPainter.h"

FlightScenario::FlightScenario(const ScenarioResources& resources)
    : resources_(resources), particles_(config::kMaxParticles, config::kSeed) {
    camera_.snap(ship_);
}

void FlightScenario::placeShip(Vector3 position, float yaw, float pitch) {
    ship_.place(position, yaw, pitch);
    camera_.snap(ship_);
}

void FlightScenario::carryShip(Vector3 center, Vector3 axis, float angle) {
    ship_.carry(center, axis, angle);
    camera_.carry(axis, angle);
    particles_.turn(center, axis, angle);
}

void FlightScenario::update(const InputState& input, float dt) {
    time_ += dt;
    steer(input, dt);
    updatePlace(input, dt);
    emitExhaust(dt);
    particles_.update(dt);
    recenterOrigin();
    warp_ = ship_.turbo() * config::kTurboStreak;
    camera_.widen(widening(dt));
    camera_.update(ship_, dt);  // al final: usa la posición ya recentrada
    keepCameraAbove();
}

void FlightScenario::keepCameraAbove() {
    constexpr float kMargin = 1.6f;
    const Vector3 eye = camera_.view().position;
    const float under = floorHeight(eye) + kMargin - eye.y;
    if (under > 0.0f) camera_.raise(under);
}

float FlightScenario::widening(float) {
    return ship_.turbo() * config::kTurboFov;
}

Matrix FlightScenario::shipShape() const {
    return MatrixIdentity();
}

void FlightScenario::travel(float warp, float dt) {
    time_ += dt;
    warp_ = warp;
    camera_.widen(warp * config::kTravelFov);
    particles_.update(dt);
}

void FlightScenario::emitExhaust(float dt) {
    const float power = Clamp(ship_.speed() / config::kCruiseSpeed, 0.0f, 1.0f);
    exhaust_ += config::kExhaustPerSecond * power * dt;
    const Color color = ColorLerp({255, 130, 50, 150}, {100, 160, 255, 170}, ship_.turbo());
    const Vector3 velocity = ship_.velocity() - ship_.forward() * (14.0f + 26.0f * ship_.turbo());
    for (; exhaust_ >= 1.0f; exhaust_ -= 1.0f) {
        for (int i = 0; i < 2; ++i) particles_.exhaust(ship_.enginePosition(i), velocity, 0.28f, color);
    }
}

void FlightScenario::recenterOrigin() {
    if (Vector3Length(ship_.position()) < config::kOriginShiftDistance) return;
    const Vector3 offset = Vector3Negate(ship_.position());
    ship_.shift(offset);
    particles_.shift(offset);
    shiftPlace(offset);
}

void FlightScenario::draw() {
    const Camera3D& view = camera_.view();
    BeginMode3D(view);
    resources_.painter.begin(view, time_);
    drawPlace(view);
    if (shipShown()) {
        resources_.shipModel.draw(ship_, lightDirection(), shipShape());
        resources_.shipModel.drawFlames(ship_, resources_.painter, time_);
    }
    particles_.draw(view);
    drawOver(view);
    EndMode3D();
}

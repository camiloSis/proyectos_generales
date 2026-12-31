#include "scenes/SpinStation.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/SkyPair.h"

namespace {

constexpr float kEyeHeight = 1.7f;
constexpr float kBodyRadius = 0.45f;
constexpr float kWalkSpeed = 4.0f, kRunSpeed = 8.0f;
constexpr float kStepResponse = 8.0f;
constexpr float kThrowSpeed = 30.0f, kMinThrow = 10.0f, kMaxThrow = 40.0f;
constexpr float kThrowRate = 12.0f;     // m/s por segundo con la flecha pulsada
constexpr float kAxisPlace = 71.0f;     // desde donde se ve la estación entera
constexpr float kAxisFov = 78.0f;
constexpr float kRiseTime = 1.1f;       // de una vista a la otra
constexpr float kLevelRate = 3.0f;      // con que se endereza la vista al dejar de ser inercial
constexpr float kMaxAside = 50.0f * DEG2RAD;
constexpr float kMessageTime = 7.0f;
constexpr Vector3 kStart{-1.5f, 0.0f, 1.6f};
constexpr float kStartYaw = 0.07f, kStartPitch = 0.28f;
constexpr Color kTrailInside{255, 150, 40, 255}, kTrailOutside{70, 205, 255, 255};

Quaternion facing(Vector3 forward, Vector3 up) {
    const Vector3 back = Vector3Negate(Vector3Normalize(forward));
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(up, back));
    const Vector3 top = Vector3CrossProduct(back, right);
    return QuaternionFromMatrix({right.x, top.x, back.x, 0.0f, right.y, top.y, back.y, 0.0f, right.z, top.z, back.z, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f});
}

}  // namespace

SpinStation::SpinStation(const SceneSpec& spec)
    : sky_(loadSky(spec.panoramas.home, false)), place_(kStart), yaw_(kStartYaw), pitch_(kStartPitch), throwSpeed_(kThrowSpeed) {
    trail_.reserve(1300);
    placeCamera();
}

void SpinStation::say(const char* text) {
    message_ = text;
    messageTime_ = kMessageTime;
}

Vector3 SpinStation::heading() const {
    const habitat::Axes axes = habitat::axesAt(place_.x);
    const Vector3 flat = axes.around * std::cos(yaw_) - Vector3{0.0f, 0.0f, std::sin(yaw_)};
    return flat * std::cos(pitch_) + axes.up * std::sin(pitch_);
}

void SpinStation::lookAround(const InputState& input) {
    if (aloft()) {
        asideYaw_ = Clamp(asideYaw_ + input.yaw, -kMaxAside, kMaxAside);
        asidePitch_ = Clamp(asidePitch_ + input.pitch, -kMaxAside, kMaxAside);
        return;
    }
    const float limit = config::kMaxPitchDegrees * DEG2RAD;
    yaw_ = std::remainder(yaw_ + input.yaw, 2.0f * PI);
    pitch_ = Clamp(pitch_ + input.pitch, -limit, limit);
}

void SpinStation::walk(const InputState& input, float dt) {
    Vector3 wanted{};
    if (!aloft()) {
        // En el plano desenrollado: x es el arco y z el eje.
        const Vector3 ahead{std::cos(yaw_), 0.0f, -std::sin(yaw_)}, right{std::sin(yaw_), 0.0f, std::cos(yaw_)};
        wanted = ahead * input.throttle + right * input.strafe;
        if (Vector3Length(wanted) > 1.0f) wanted = Vector3Normalize(wanted);
        wanted = wanted * (input.turbo ? kRunSpeed : kWalkSpeed);
    }
    pace_ = Vector3Lerp(pace_, wanted, 1.0f - std::exp(-kStepResponse * dt));
    place_ = place_ + pace_ * dt;
    // El cuerpo como una esfera a media altura: así no cuenta el suelo.
    for (int i = 0; i < 3; ++i) {
        habitat::Touch touch;
        if (!habitat::touches({place_.x, 1.0f, place_.z}, kBodyRadius, touch)) break;
        place_.x += touch.normal.x * touch.depth;
        place_.z += touch.normal.z * touch.depth;
    }
    place_.x = std::remainder(place_.x, 2.0f * PI * habitat::kRadius);
}

void SpinStation::throwBall() {
    const habitat::Axes axes = habitat::axesAt(place_.x);
    const Vector3 forward = heading();
    const Vector3 hand = habitat::roll(place_) + axes.up * (kEyeHeight - 0.1f) + forward * 0.35f;
    ball_.launch(hand, forward * throwSpeed_ + axes.around * pace_.x + Vector3{0.0f, 0.0f, pace_.z}, angle_);
    play(SoundCue::Click, 0.5f);
}

void SpinStation::followBall(float dt) {
    const bool before = ball_.flying();
    ball_.update(angle_, dt);
    const float knock = ball_.takeKnock();
    if (knock > 1.5f) {
        const float distance = Vector3Distance(ball_.position(), camera_.position);
        play(SoundCue::Crash, std::min(knock / 40.0f, 0.5f) / (1.0f + distance / 40.0f));
    }
    if (before && !ball_.flying()) {
        say(TextFormat("%.1f s en el aire. Desde dentro la estela se aparta %.1f m de una recta; desde fuera es recta.",
                       static_cast<double>(ball_.flightTime()), static_cast<double>(ball_.bend())));
    }
}

void SpinStation::update(const InputState& input, float dt) {
    time_ += dt;
    messageTime_ -= dt;
    if (messageTime_ <= 0.0f) message_.clear();
    widen_ = 0.0f;

    if (input.action || input.mode) {
        if (rise_ <= 0.0f) {
            // El que lanza queda abajo en la imagen.
            tilt_ = place_.x / habitat::kRadius;
            asideYaw_ = asidePitch_ = 0.0f;
        }
        if (input.action) {
            inertial_ = !inertial_;
            say(inertial_ ? "Vista inercial: la estación gira y la pelota va recta." : "Vista giratoria: la estación parece quieta y la pelota se curva.");
        } else if (inertial_) {
            say("La vista inercial es siempre desde el eje. Pulsa E para volver.");
        } else {
            fromAxis_ = !fromAxis_;
        }
    }
    throwSpeed_ = Clamp(throwSpeed_ + input.resize * kThrowRate * dt, kMinThrow, kMaxThrow);
    lookAround(input);
    walk(input, dt);
    if (input.fire && !holding_) throwBall();
    holding_ = input.fire;
    followBall(dt);
    angle_ = std::fmod(angle_ + static_cast<double>(habitat::kSpin * dt), 2.0 * static_cast<double>(PI));
    moveView(dt);
}

void SpinStation::travel(float warp, float dt) {
    time_ += dt;
    angle_ = std::fmod(angle_ + static_cast<double>(habitat::kSpin * dt), 2.0 * static_cast<double>(PI));
    widen_ = warp * config::kTravelFov;
    placeCamera();
}

void SpinStation::moveView(float dt) {
    if (inertial_) {
        // Quieta en el espacio: respecto a la estación, gira al revés.
        tilt_ -= habitat::kSpin * dt;
    } else {
        const float level = place_.x / habitat::kRadius;
        tilt_ = level + std::remainder(tilt_ - level, 2.0f * PI) * std::exp(-kLevelRate * dt);
    }
    rise_ = Clamp(rise_ + (aloft() ? dt : -dt) / kRiseTime, 0.0f, 1.0f);
    placeCamera();
}

SpinStation::Pose SpinStation::standing() const {
    const habitat::Axes axes = habitat::axesAt(place_.x);
    return {habitat::roll(place_) + axes.up * kEyeHeight, facing(heading(), axes.up), config::kCameraFov};
}

SpinStation::Pose SpinStation::hanging() const {
    const Vector3 up = habitat::axesAt(tilt_ * habitat::kRadius).up;
    const Quaternion aside = QuaternionFromEuler(asidePitch_, asideYaw_, 0.0f);
    return {{0.0f, 0.0f, kAxisPlace}, QuaternionMultiply(facing({0.0f, 0.0f, -1.0f}, up), aside), kAxisFov};
}

void SpinStation::placeCamera() {
    const float t = rise_ * rise_ * (3.0f - 2.0f * rise_);
    const Pose low = standing(), high = hanging();
    const Vector3 position = Vector3Lerp(low.position, high.position, t);
    const Quaternion turn = QuaternionSlerp(low.turn, high.turn, t);
    camera_.position = habitat::turn(position, angle_);
    camera_.target = camera_.position + habitat::turn(Vector3RotateByQuaternion({0.0f, 0.0f, -1.0f}, turn), angle_);
    camera_.up = habitat::turn(Vector3RotateByQuaternion({0.0f, 1.0f, 0.0f}, turn), angle_);
    camera_.fovy = std::min(Lerp(low.fov, high.fov, t) + widen_, 130.0f);
    camera_.projection = CAMERA_PERSPECTIVE;
}

std::optional<Vector3> SpinStation::aim() const {
    if (rise_ > 0.0f) return std::nullopt;
    return camera_.position + (camera_.target - camera_.position) * 100.0f;
}

std::string SpinStation::status() const {
    const char* view = inertial_ ? "inercial, desde el eje" : fromAxis_ ? "giratoria, desde el eje" : "giratoria, a pie";
    return TextFormat("Vista %s    Lanzamiento: %.0f m/s", view, static_cast<double>(throwSpeed_));
}

std::vector<ScenarioLabel> SpinStation::labels() const {
    std::vector<ScenarioLabel> labels;
    if (rise_ >= 1.0f) {
        const Vector3 head = habitat::roll({place_.x, 2.0f, place_.z});
        labels.push_back({"Tú", habitat::turn(head, angle_), 0.5f});
        if (ball_.thrown()) labels.push_back({"Pelota", ball_.position(), 0.5f});
    }
    return labels;
}

std::vector<ScenarioReadout> SpinStation::readouts() const {
    std::vector<ScenarioReadout> rows;
    if (ball_.thrown()) {
        rows.push_back({"Pelota desde dentro", TextFormat("%.1f m/s", static_cast<double>(ball_.speedInside()))});
        rows.push_back({"Pelota desde fuera", TextFormat("%.1f m/s", static_cast<double>(ball_.speedOutside()))});
    }
    rows.push_back({"Giro", TextFormat("%.0f vueltas/min", static_cast<double>(habitat::kTurnsPerMinute))});
    // Al correr a favor del giro se pesa más; en contra, menos.
    rows.push_back({"Gravedad simulada", TextFormat("%.2f g", static_cast<double>(habitat::gravity(pace_.x)))});
    return rows;
}

void SpinStation::draw() {
    BeginMode3D(camera_);
    sky_->draw(camera_, false, 1.0f);
    habitat_.draw(camera_.position, angle_, time_);
    if (rise_ > 0.12f) habitat_.drawPerson(place_, yaw_, angle_);
    if (ball_.thrown()) {
        ball_.trail(trail_, !inertial_, angle_);
        drawTrail();
        // De lejos se agranda: a su tamaño real no se vería.
        const float distance = Vector3Distance(ball_.position(), camera_.position);
        DrawSphereEx(ball_.position(), std::max(SpinBall::kRadius, distance * 0.0055f), 12, 14, WHITE);
    }
    EndMode3D();
}

void SpinStation::drawTrail() const {
    if (trail_.size() < 2) return;
    const Color color = inertial_ ? kTrailOutside : kTrailInside;
    // Cinta de cara a la cámara, con el mismo grosor en pantalla de cerca y de lejos.
    const auto side = [&](std::size_t i) {
        const Vector3 along = trail_[std::min(i + 1, trail_.size() - 1)] - trail_[i > 0 ? i - 1 : 0];
        const Vector3 toEye = camera_.position - trail_[i];
        const float width = Clamp(Vector3Length(toEye) * 0.003f, 0.01f, 0.3f);
        return Vector3Normalize(Vector3CrossProduct(along, toEye)) * width;
    };
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    for (std::size_t i = 0; i + 1 < trail_.size(); ++i) {
        const Vector3 a = side(i), b = side(i + 1);
        DrawTriangle3D(trail_[i] - a, trail_[i + 1] - b, trail_[i + 1] + b, color);
        DrawTriangle3D(trail_[i] - a, trail_[i + 1] + b, trail_[i] + a, color);
    }
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}

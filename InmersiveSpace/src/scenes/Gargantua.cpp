#include "scenes/Gargantua.h"

#include <algorithm>
#include <cmath>

#include "core/Config.h"
#include "raymath.h"
#include "systems/Collision.h"
#include "systems/Tide.h"
#include "ui/ErgosphereMap.h"
#include "ui/Fonts.h"
#include "ui/PenroseMap.h"
#include "world/Kerr.h"

namespace {

constexpr float kDiscOuter = 11.0f;
constexpr float kElevation = 0.11f;  // radianes sobre el disco al llegar: casi de canto
constexpr float kSpinRate = 0.25f;   // por segundo, con las flechas
constexpr double kAuPerSolarMass = 1.97413e-8;  // radio de Schwarzschild de un Sol: 2,953 km
constexpr float kDragResponse = 3.0f;  // rapidez con que cede al arrastre o lo frena
constexpr float kDragFade = 0.6f;     // del horizonte: más adentro el juego ya no arrastra
constexpr double kErgosphereNear = 8.0;  // en M: desde aquí se muestra en el HUD
constexpr float kRingTouch = 3.4f;     // distancia al anillo a la que choca la nave
constexpr float kWreckTime = 2.4f;    // segundos entre el choque y el reinicio
constexpr float kFadeTime = 0.6f;
constexpr float kRepulsion = 0.25f;   // la fuerza del antiverso, respecto a la del agujero
constexpr float kRepulsionCore = 0.77f;  // radios: más cerca se suaviza, y en el centro es cero
constexpr float kProbeNear = 6.0f;    // radios: más cerca no se es un observador lejano
constexpr float kProbeLost = 4.0f;
constexpr float kFallFrom = 1.5f;     // radios: distancia mínima para empezar la caída física
constexpr float kProbeStill = 1.0f;   // velocidad máxima para soltarla
constexpr double kProbeDark = 0.03;   // g con que ya no se ve
constexpr float kProbeRoll = 0.8f;    // radianes por segundo de su reloj que gira sobre sí misma
constexpr float kFlashTime = 0.12f;   // segundos de su reloj que dura un pulso
constexpr float kHottest = 12000.0f;  // kelvin en el borde interior del disco realista
constexpr float kHeatRate = 1.0f;    // por segundo
constexpr float kDiscFade = 1.0f;    // por segundo
constexpr float kGoalRate = 0.6f;    // por segundo, al tocar D
constexpr float kDopplerRate = 1.6f; // por segundo, al activarlo o quitarlo
const Vector3 kDiscAxis = Vector3Normalize({0.13f, 0.99f, 0.0f});

}  // namespace

Gargantua::Gargantua(const ScenarioResources& resources, const SceneSpec& spec)
    : FlightScenario(resources),
      sky_(loadSky(spec.panoramas.other, true)),  // está en el otro universo
      lens_(spec.spin >= 0.0f),
      stars_(config::kNearStars, config::kNearStarRange, 0.12f, config::kSeed + 4),
      flow_(config::kSeed + 60),
      ergosphere_(config::kSeed + 61) {
    view_.active = true;
    view_.radius = spec.radius;
    view_.disc = true;
    view_.cinematic = true;
    view_.doppler = 0.0f;
    view_.discAxis = kDiscAxis;
    view_.discSide = Vector3Normalize(Vector3CrossProduct(kDiscAxis, {0.0f, 0.0f, 1.0f}));
    view_.discOuter = kDiscOuter;
    view_.color = spec.color;
    arrival_ = spec.arrival;
    restart();
    view_.rotating = spec.spin >= 0.0f && lens_.canRotate();  // sin su shader queda el agujero sin giro
    if (view_.rotating) {
        ring_ = std::make_unique<RingGate>();
        antiSky_ = loadSky(spec.panoramas.antiverse, false);
    }
    auPerRadius_ = static_cast<float>(spec.solarMasses * kAuPerSolarMass);
    realSpin_ = std::max(spec.spin, 0.0f);
    view_.hottest = kHottest;
    realistic_ = wanted_ = view_.rotating;
    view_.doppler = view_.heat = realistic_ ? 1.0f : 0.0f;
    setSpin(view_.rotating ? realSpin_ : 0.0f);
}

void Gargantua::setSpin(float spin) {
    view_.spin = Clamp(spin, 0.0f, kerr::kMaxSpin);
    view_.discInner = kerr::innerStableOrbit(view_.spin);
    view_.discRate = kerr::orbitRate(view_.spin, view_.discInner) * config::kHoleLightSpeed / view_.radius;
    updateGravity();
    if (ring_) ring_->place(view_.center, view_.discAxis, 0.5f * view_.spin * view_.radius);
}

float Gargantua::horizon() const {
    if (!view_.rotating) return view_.radius;
    const float up = Vector3DotProduct(Vector3Normalize(ship_.position() - view_.center), view_.discAxis);
    return view_.radius * kerr::horizonAlong(view_.spin, up);
}

float Gargantua::distance() const {
    return Vector3Distance(ship_.position(), view_.center) / horizon();
}

void Gargantua::updateGravity(float share) {
    gravity_.clear();
    const float mu = 0.5f * config::kHoleLightSpeed * config::kHoleLightSpeed * view_.radius * share;
    // Con giro el horizonte es menor: la misma masa atrae igual de lejos.
    gravity_.add({view_.center, horizon(), mu, true, 0.0f});
}

void Gargantua::say(const char* text) {
    message_ = text;
    messageTime_ = config::kMessageTime;
}

void Gargantua::releaseProbe() {
    if (flight_.active() || distance() < kProbeNear) {
        say(TextFormat("Para soltar la sonda, aléjate a más de %.0f radios.", static_cast<double>(kProbeNear)));
        return;
    }
    if (Vector3Length(ship_.velocity()) > kProbeStill) {
        say("Para soltar la sonda, detén la nave: se observa estando quieto.");
        return;
    }
    // A un lado, para que la nave no la tape.
    const Vector3 side = Vector3Normalize(Vector3CrossProduct(ship_.forward(), {0.0f, 1.0f, 0.0f}));
    const Vector3 offset = ship_.position() + side * 9.0f + Vector3{0.0f, 5.0f, 0.0f} - view_.center;
    probeAxis_ = Vector3Normalize(offset);
    probe_.release(static_cast<double>(Vector3Length(offset) / view_.radius), static_cast<double>(view_.radius / config::kHoleLightSpeed));
    probeGone_ = false;
    play(SoundCue::Shot, 0.4f);
    say("Nave sonda en caída: da un destello por cada segundo de su reloj.");
}

void Gargantua::watchProbe(float dt) {
    if (!probe_.active()) return;
    if (distance() < kProbeLost) {
        probe_.clear();
        say("Sonda perdida: estas lecturas valen para quien mira desde lejos.");
        return;
    }
    probe_.update(static_cast<double>(dt));
    if (probe_.pulsed()) play(SoundCue::Click, 0.6f * Beacon::brightness(static_cast<float>(probe_.shift())) + 0.05f);
    if (!probeGone_ && probe_.shift() < kProbeDark) {
        probeGone_ = true;
        say(TextFormat("La nave sonda se apagó sin verse cruzar. Su reloj se acerca a %.2f s, pero nunca lo verás llegar.", probe_.crossingClock()));
    }
}

Vector3 Gargantua::probePosition() const {
    return view_.center + probeAxis_ * (static_cast<float>(probe_.distance()) * view_.radius);
}

void Gargantua::setRealistic(bool realistic) {
    realistic_ = wanted_ = realistic;
    shadowView_ = false;
    goal_ = realistic ? realSpin_ : 0.0f;
    say(realistic ? "Modo realista: gira, el disco es más caliente y brilla más el lado que se acerca."
                  : "Modo película: sin Doppler, disco menos caliente y sombra redonda.");
}

void Gargantua::report(HoleFlight::Event event) {
    if (event == HoleFlight::Event::None) return;
    if (event != HoleFlight::Event::GravityBack) play(SoundCue::Portal, 0.9f);
    say(HoleFlight::message(event));
}

void Gargantua::steer(const InputState& input, float dt) {
    before_ = ship_.position();
    if (wrecked_ > 0.0f) return;
    if (beyond_) {
        steerBeyond(input, dt);
        return;
    }
    if (view_.rotating) {
        // El horizonte está achatado: depende de la dirección.
        updateGravity();
        // De la ergosfera se puede salir: el motor compensa casi toda la gravedad.
        const float share = HoleFlight::engineShare(input, Vector3Length(gravity_.accelerationAt(ship_.position())));
        updateGravity(share);
        flight_.steer(ship_, input, gravity_, view_.center, horizon(), dt);
        if (!flight_.active()) HoleFlight::grip(ship_, input, share, dt);
        dragShip(input, dt);
        return;
    }
    if (fall_.active()) {
        // El motor la interrumpe.
        if (!input.freeFall && !input.turbo && input.throttle == 0.0f) {
            continueFall(input, dt);
            return;
        }
        endFall();
    } else if (mapShown_ && input.freeFall && !flight_.active() && ship_.mode() != FlightMode::FreeFall && distance() > kFallFrom) {
        beginFall();
        return;
    }
    flight_.steer(ship_, input, gravity_, view_.center, horizon(), dt);
}

void Gargantua::steerBeyond(const InputState& input, float dt) {
    // En r negativa la masa actúa como si fuera negativa: empuja hacia fuera.
    const Vector3 offset = ship_.position() - view_.center;
    const float r = Vector3Length(offset) / view_.radius;
    const float mu = 0.5f * config::kHoleLightSpeed * config::kHoleLightSpeed / view_.radius;
    const float force = kRepulsion * mu / std::pow(r * r + kRepulsionCore * kRepulsionCore, 1.5f);
    const float share = HoleFlight::engineShare(input, force * r);
    if (ship_.mode() != FlightMode::Anchored) ship_.push(offset / view_.radius * (force * share * dt));
    ship_.update(input, calm(), dt, flight_.pace(distance(), horizon()));
    HoleFlight::grip(ship_, input, share, dt);
    dragged_ = spinning_ = 0.0f;
}

float Gargantua::ringShown() const {
    if (!ring_ || !ring_->open()) return 0.0f;
    if (beyond_) return 1.0f;
    const kerr::Drag here = dragHere();
    const float t = Clamp(static_cast<float>((1.0 - here.r / here.horizon) / 0.38), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

bool Gargantua::cameraBeyond(Vector3 eye) const {
    // La cámara va detrás de la nave: cruza el anillo un poco después.
    return beyond_ != (ringShown() > 0.0f && ring_->crossed(ship_.position(), eye));
}

void Gargantua::watchRing(float dt) {
    const float relight = dt / kFadeTime;
    beyondLight_ += Clamp((beyond_ ? 1.0f : 0.0f) - beyondLight_, -relight, relight);
    blackout_ = std::max(blackout_ - dt / kFadeTime, 0.0f);
    if (wrecked_ > 0.0f) {
        wrecked_ -= dt;
        if (wrecked_ > 0.0f) {
            blackout_ = Clamp(1.0f - wrecked_ / kFadeTime, 0.0f, 1.0f);
            return;
        }
        restart();
        blackout_ = 1.0f;
        say("Nave nueva: vuelves al punto de llegada.");
        return;
    }
    if (ringShown() <= 0.0f || (!beyond_ && !flight_.active())) return;
    if (ring_->gap(before_, ship_.position()) < kRingTouch) {
        particles().explode(ship_.position(), 8.0f, 120, {255, 150, 70, 255});
        shake(1.0f);
        play(SoundCue::Explosion, 1.0f);
        ship_.place(ship_.position(), ship_.yaw(), ship_.pitch());
        wrecked_ = kWreckTime;
        say("Tocaste el anillo singular: la nave quedó destruida.");
    } else if (ring_->crossed(before_, ship_.position())) {
        beyond_ = !beyond_;
        play(SoundCue::Portal, 0.9f);
        say(beyond_ ? "Antiverso: aquí la gravedad repele. Para volver, cruza otra vez el anillo."
                    : "De vuelta en el interior del agujero negro.");
    }
}

void Gargantua::restart() {
    placeShip(view_.center + Vector3{0.0f, arrival_ * std::sin(kElevation), arrival_ * std::cos(kElevation)}, 0.0f, -kElevation);
    before_ = ship_.position();
    particles().clear();
    flight_.reset();
    beyond_ = inErgosphere_ = false;
    dragged_ = spinning_ = 0.0f;
}

kerr::Drag Gargantua::dragHere() const {
    const Vector3 offset = (ship_.position() - view_.center) / (0.5f * view_.radius);
    const float height = Vector3DotProduct(offset, view_.discAxis);
    return kerr::dragAt(view_.spin, height, Vector3Length(offset - view_.discAxis * height));
}

bool Gargantua::nearErgosphere() const {
    return view_.rotating && !beyond_ && (ergosphere_.wanted() || dragHere().r < kErgosphereNear);
}

void Gargantua::dragShip(const InputState& input, float dt) {
    if (dt <= 0.0f) return;
    kerr::Drag drag = dragHere();
    const float unit = dragUnit();
    const float fade = Clamp((static_cast<float>(drag.r / drag.horizon) - kDragFade) / (1.0f - kDragFade), 0.0f, 1.0f);
    const float omega = static_cast<float>(drag.omega) / unit * fade;
    const float least = static_cast<float>(drag.least) / unit * fade;
    const float most = static_cast<float>(drag.most) / unit * fade;
    // Anclada o frenando, el motor se opone al giro todo lo que permite la luz: fuera de la ergosfera
    // lo anula, y dentro no puede.
    const bool holding = ship_.mode() == FlightMode::Anchored || (ship_.mode() == FlightMode::Powered && input.throttle < 0.0f);
    const float goal = holding ? std::max(least, 0.0f) : omega;
    dragged_ += (goal - dragged_) * (1.0f - std::exp(-kDragResponse * dt));

    // Lo que ya giró por su cuenta en este cuadro.
    const Vector3 axis = view_.discAxis;
    const Vector3 from = before_ - view_.center, to = ship_.position() - view_.center;
    const Vector3 a = from - axis * Vector3DotProduct(from, axis), b = to - axis * Vector3DotProduct(to, axis);
    const float own = std::atan2(Vector3DotProduct(Vector3CrossProduct(a, b), axis), Vector3DotProduct(a, b)) / dt;
    spinning_ = own + dragged_;
    if (least > 0.0f && !(drag.r < drag.horizon)) spinning_ = Clamp(spinning_, least, most);
    const float angle = (spinning_ - own) * dt;
    carryShip(view_.center, axis, angle);
    before_ = view_.center + Vector3RotateByAxisAngle(from, axis, angle);
}

void Gargantua::beginFall() {
    const Vector3 offset = ship_.position() - view_.center;
    fallAxis_ = Vector3Normalize(offset);
    fall_.start(static_cast<double>(Vector3Length(offset) / view_.radius), static_cast<double>(view_.radius / config::kHoleLightSpeed));
    say("Caída física: sin motor y a la velocidad del espacio que cae. W, S, Shift o F la interrumpen.");
}

void Gargantua::continueFall(const InputState& input, float dt) {
    if (dt <= 0.0f) return;
    const bool outside = fall_.distance() > 1.0;
    fall_.update(static_cast<double>(dt));
    const Vector3 goal = view_.center + fallAxis_ * (static_cast<float>(fall_.distance()) * view_.radius);
    InputState look;
    look.yaw = input.yaw;
    look.pitch = input.pitch;
    ship_.fall((goal - ship_.position()) / dt);
    ship_.update(look, calm(), dt);
    ship_.shift(goal - ship_.position());  // lo que quede por redondeo
    if (outside && fall_.distance() <= 1.0) {
        play(SoundCue::Portal, 0.9f);
        say("Cruzaste el horizonte y no se nota nada. Mira el mapa: cualquier futuro acaba en la singularidad.");
    }
    if (!fall_.finished()) return;
    const double clock = fall_.clock();
    endFall();
    say(TextFormat("Singularidad: la línea acaba aquí, a los %.2f s de tu reloj. Seguir volando es licencia del juego.", clock));
}

void Gargantua::endFall() {
    fall_.stop();
    if (distance() < 1.0f) flight_.enter(ship_, view_.center, horizon());
}

void Gargantua::updatePlace(const InputState& input, float dt) {
    messageTime_ -= dt;
    if (messageTime_ <= 0.0f) message_.clear();
    if (ring_) watchRing(dt);
    if (beyond_ || wrecked_ > 0.0f) {
        // Allí no hay horizonte que cruzar.
    } else if (fall_.active()) {
        dt *= static_cast<float>(fall_.pace());  // lo demás va al ritmo del reloj de la nave
    } else if (flight_.active()) {
        report(flight_.settle(ship_, before_, view_.center, horizon(), dt, !(ring_ && ring_->open())));
    } else if (distance() < 1.0f || collision::sweepSphere(before_, ship_.position(), view_.center, horizon()) >= 0.0f) {
        report(flight_.enter(ship_, view_.center, horizon()));
    }
    if (input.action) wanted_ = !wanted_;
    if (beyond_ && (input.mode || input.tapRight || input.adjust != 0.0f)) say("El giro del agujero solo se cambia desde el otro lado del anillo.");
    if (view_.rotating && !beyond_) {
        if (input.mode) setRealistic(!realistic_);
        if (input.tapRight) {
            shadowView_ = !shadowView_;
            if (shadowView_) usualSpin_ = goal_ >= 0.0f ? goal_ : view_.spin;
            goal_ = shadowView_ ? kerr::kMaxSpin : usualSpin_;
        }
        const float warming = kHeatRate * dt;
        view_.heat += std::clamp((realistic_ ? 1.0f : 0.0f) - view_.heat, -warming, warming);
        const float fade = kDiscFade * dt;
        view_.discShown += std::clamp((shadowView_ ? 0.0f : 1.0f) - view_.discShown, -fade, fade);
        if (input.adjust != 0.0f) {
            goal_ = -1.0f;
            setSpin(view_.spin + input.adjust * kSpinRate * dt);
        } else if (goal_ >= 0.0f) {
            const float step = kGoalRate * dt;
            setSpin(view_.spin + std::clamp(goal_ - view_.spin, -step, step));
            if (view_.spin == goal_) goal_ = -1.0f;
        }
    }
    if (view_.rotating && !beyond_) {
        if (input.flow) {
            ergosphere_.toggle();
            say(ergosphere_.wanted() && view_.spin < 0.02f ? "Sin giro no hay ergosfera. Pulsa R o usa las flechas para que gire."
                : ergosphere_.wanted() ? "En naranja, la ergosfera: ahí el espacio gira tan rápido que nada puede quedarse quieto."
                                     : "Ergosfera oculta.");
        }
        ergosphere_.update(dt, dragUnit(), view_.spin);
        const kerr::Drag drag = dragHere();
        // Con un margen, para no repetir el aviso en el borde.
        if (!inErgosphere_ && drag.inside() && drag.r < drag.ergosphere * 0.99) {
            inErgosphere_ = true;
            if (!flight_.active()) say("Entraste en la ergosfera: ningún motor puede impedir que gires con el agujero, pero aún puedes salir.");
        } else if (inErgosphere_ && (drag.r > drag.ergosphere * 1.01 || drag.r < drag.horizon)) {
            inErgosphere_ = false;
            if (!flight_.active() && drag.r > drag.horizon) say("Saliste de la ergosfera. Es posible porque está fuera del horizonte.");
        }
    }
    if (!view_.rotating) {
        if (input.probe) releaseProbe();
        watchProbe(dt);
        if (input.map) {
            mapShown_ = !mapShown_;
            if (mapShown_ && !fall_.active()) say("El mapa vale para una caída física. Pulsa F para dejar caer la nave.");
        }
        if (input.flow) {
            flow_.toggle();
            say(flow_.wanted() ? "El espacio cae como una cascada. En el horizonte lo hace a la velocidad de la luz: nada puede remontarlo."
                               : "Cascada oculta.");
        }
        flow_.update(dt, view_.radius / config::kHoleLightSpeed, (ship_.position() - view_.center) / view_.radius);
    }
    turned_ += view_.discRate * dt;
    const float step = kDopplerRate * dt;
    view_.doppler += std::clamp((wanted_ ? 1.0f : 0.0f) - view_.doppler, -step, step);
    stars_.update(ship_.position());
}

void Gargantua::shiftPlace(Vector3 offset) {
    view_.center += offset;
    before_ += offset;
    stars_.shift(offset);
    updateGravity();
    if (ring_) ring_->place(view_.center, view_.discAxis, ring_->radius());
}

void Gargantua::travel(float warp, float dt) {
    FlightScenario::travel(warp, dt);
    turned_ += view_.discRate * dt;
    stars_.shift(ship_.forward() * (-warp * config::kTravelStarSpeed * dt));
    stars_.update(ship_.position());
}

std::string Gargantua::status() const {
    if (beyond_) return TextFormat("Antiverso    Al anillo: %.*f radios", distance() < 10.0f ? 2 : 0, static_cast<double>(distance()));
    std::string text = TextFormat("Al centro: %.*f radios", distance() < 10.0f ? 2 : 0, static_cast<double>(distance()));
    if (auPerRadius_ > 0.0f) {
        const float au = Vector3Distance(ship_.position(), view_.center) / view_.radius * auPerRadius_;
        text += TextFormat(" (%.*f UA)", au < 10.0f ? 2 : 0, static_cast<double>(au));
    }
    if (view_.rotating) text += realistic_ ? "    Modo: realista" : "    Modo: película";
    text += wanted_ ? "    Doppler: sí" : "    Doppler: no";
    if (view_.rotating) text += TextFormat("    Giro: %.2f", static_cast<double>(view_.spin));
    return text;
}

const char* Gargantua::help() const {
    return view_.rotating ? "R: película/realista    Toca D: sombra    Flechas izq./der.: giro    C: ergosfera    E: Doppler    F: caída libre    M: destinos    N: sonido    Esc: pausa"
                          : "P: Penrose    C: cascada    G: sonda    E: Doppler    F: caída libre    M: destinos    N: sonido    Esc: pausa";
}

std::vector<ScenarioLabel> Gargantua::labels() const {
    std::vector<ScenarioLabel> labels;
    if (ringShown() > 0.5f) {
        if (distance() > 0.9f || !beyond_) labels.push_back({beyond_ ? "Anillo: vuelta al universo" : "Anillo singular", view_.center, ring_->radius()});
        return labels;
    }
    if (distance() >= kDiscOuter) labels.push_back({"Gargantúa", view_.center, view_.radius * 5.0f});
    if (flow_.wanted() && distance() > 1.0f) labels.push_back({"Horizonte", view_.center, view_.radius});
    if (probe_.active()) labels.push_back({probeGone_ ? "Nave sonda (ya no se ve)" : "Nave sonda", probePosition(), Vector3Distance(probePosition(), camera().position) * 0.085f});
    return labels;
}

std::vector<ScenarioReadout> Gargantua::readouts() const {
    std::vector<ScenarioReadout> rows;
    if (beyond_) return {{"La gravedad", "repele"}, {"Radio del anillo", TextFormat("%.2f radios", static_cast<double>(ring_->radius() / view_.radius))}};
    if (flow_.wanted()) rows.push_back({"Caída del espacio aquí", TextFormat("%.2f c", static_cast<double>(SpaceFlow::speed(distance())))});
    if (fall_.active()) {
        rows.push_back({"Tu reloj en la caída", TextFormat("%.3f s", fall_.clock())});
        const double pace = fall_.pace();
        rows.push_back({"Ritmo en pantalla", pace > 0.99 ? std::string("real") : std::string(TextFormat("%.0f veces más lento", 1.0 / pace))});
    }
    if (nearErgosphere()) {
        const kerr::Drag drag = dragHere();
        const float gap = 0.5f * static_cast<float>(drag.r - drag.ergosphere);  // en radios de Schwarzschild
        const double degrees = static_cast<double>(RAD2DEG);
        rows.push_back({"Hasta la ergosfera", drag.r < drag.horizon ? std::string("dentro del horizonte")
                                              : drag.inside()       ? std::string("dentro")
                                              : auPerRadius_ > 0.0f ? std::string(TextFormat("%.2f UA", static_cast<double>(gap * auPerRadius_)))
                                                                    : std::string(TextFormat("%.2f radios", static_cast<double>(gap)))});
        rows.push_back({"El espacio gira a", TextFormat("%.1f °/s", drag.omega / static_cast<double>(dragUnit()) * degrees)});
        if (drag.inside()) rows.push_back({"Mínimo posible", TextFormat("%.1f °/s", drag.least / static_cast<double>(dragUnit()) * degrees)});
        rows.push_back({"Tú giras a", TextFormat("%.1f °/s", static_cast<double>(spinning_) * degrees)});
    }
    if (ringShown() > 0.0f) rows.push_back({"Al anillo", TextFormat("%.2f radios", static_cast<double>(ring_->gap(ship_.position(), ship_.position()) / view_.radius))});
    if (!probe_.active()) return rows;
    const bool late = probe_.waiting() > probe_.lastGap();
    rows.push_back({"Reloj de la sonda", TextFormat("%.2f s", probe_.clock())});
    rows.push_back({"Tu reloj", TextFormat("%.2f s", probe_.ownClock())});
    rows.push_back({"Entre pulsos", TextFormat(late ? "más de %.1f s" : "%.2f s", late ? probe_.waiting() : probe_.lastGap())});
    rows.push_back({"Corrimiento g", TextFormat("%.3f", probe_.shift())});
    return rows;
}

Vector3 Gargantua::lightDirection() const {
    // En el antiverso no hay disco que ilumine: luz desde detrás de la cámara.
    const Vector3 behind = Vector3Normalize(Vector3{0.35f, 0.8f, 0.3f} - ship_.forward());
    // Se levanta y se acerca a la cámara: a contraluz puro la nave sería una silueta.
    const Vector3 toCenter = Vector3Normalize(view_.center - ship_.position());
    const Vector3 usual = Vector3Normalize(toCenter + Vector3{0.0f, 1.3f, 0.0f} - ship_.forward() * 0.9f);
    return Vector3Normalize(Vector3Lerp(usual, behind, beyondLight_));
}

float Gargantua::widening(float dt) {
    fov_ += (HoleFlight::widening(distance(), ship_.turbo()) - fov_) * (1.0f - std::exp(-config::kFovResponse * dt));
    return fov_;
}

Matrix Gargantua::shipShape() const {
    // Con giro, en el centro no está la singularidad sino el hueco del anillo.
    const float hollow = Clamp(view_.spin / 0.3f, 0.0f, 1.0f);
    const float stretch = 1.0f + (HoleFlight::stretch(distance()) - 1.0f) * (1.0f - hollow);
    if (stretch < 1.001f) return MatrixIdentity();
    return tide::deformation(Vector3Normalize(view_.center - ship_.position()), stretch);
}

void Gargantua::drawPlace(const Camera3D& view) {
    const Skybox& sky = *sky_;
    if (!lens_.ready()) {  // sin el shader queda el cielo
        sky.draw(view, false, 1.0f);
        return;
    }
    view_.eye = HoleFlight::eye(ship_.position(), view.position, distance());
    const float inside = ringShown();
    view_.backdrop = inside > 0.0f;
    view_.otherSide = view_.rotating && cameraBeyond(view_.eye);
    const bool beyond = ring_ && cameraBeyond(view.position);
    view_.covered = inside >= 1.0f;
    view_.beyond = beyond;
    lens_.draw(view, view_, sky.texture(), sky.texture(), turned_ / view_.discRate);
    if (inside > 0.0f) {
        ring_->drawBeyond(view, antiSky_->texture(), beyond, inside, view_.radius);
        ring_->drawRing(resources().painter, view.position, inside, time());
    }
    // Las estrellas cercanas se desvanecen al acercarse: dentro solo se ve la luz trazada.
    const float near = Clamp((Vector3Distance(view_.eye, view_.center) / horizon() - 1.0f) / 1.5f, 0.0f, 1.0f);
    const float shown = near * near * (3.0f - 2.0f * near);
    if (shown <= 0.0f) return;
    const Vector4 bend{view_.center.x, view_.center.y, view_.center.z, beyond ? 0.0f : view_.radius};
    stars_.draw(view, ship_.forward() * (warp() * config::kNearStarStreak), shown, bend);
}

void Gargantua::drawOver(const Camera3D& view) {
    flow_.draw(resources().painter, view.position, view_.center, view_.radius);
    if (!beyond_) ergosphere_.draw(resources().painter, view.position, view_.center, view_.discAxis, 0.5f * view_.radius);
    if (!probe_.active()) return;
    beacon_.draw(resources().shipModel, view, probePosition(), Vector3Negate(probeAxis_), probeLook());
}

Beacon::Look Gargantua::probeLook() const {
    // El destello y el giro van con el reloj de la sonda: también se ven cada vez más lentos.
    const double clock = probe_.clock();
    const float flash = probe_.pulses() > 0 ? std::exp(-static_cast<float>(clock - std::floor(clock)) / kFlashTime) : 0.0f;
    return {static_cast<float>(probe_.shift()), flash, static_cast<float>(clock) * kProbeRoll};
}

std::optional<Vector3> Gargantua::aim() const {
    if (probe_.active()) return std::nullopt;  // la taparía
    return FlightScenario::aim();
}

void Gargantua::drawInstruments(const Fonts& fonts) const {
    if (blackout_ > 0.0f) DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, blackout_));
    // Sobre el panel de vuelo.
    if (mapShown_) PenroseMap::draw(fonts, {22.0f, static_cast<float>(GetScreenHeight()) - 156.0f - PenroseMap::kHeight}, fall_);
    if (nearErgosphere()) ErgosphereMap::draw(fonts, {22.0f, static_cast<float>(GetScreenHeight()) - 156.0f - ErgosphereMap::kHeight}, view_.spin, dragHere());
    if (probe_.active()) drawProbeView(fonts);
}

void Gargantua::drawProbeView(const Fonts& fonts) const {
    // Visor con la sonda ampliada y, debajo, una raya por cada pulso visto en los últimos segundos.
    constexpr float kHeight = 206.0f, kSpan = 20.0f;
    constexpr Color kMuted{160, 172, 198, 255};
    const Rectangle area{static_cast<float>(GetScreenWidth()) - 322.0f, static_cast<float>(GetScreenHeight()) - 44.0f - 31.0f * static_cast<float>(readouts().size()) - kHeight, 300.0f, kHeight};
    DrawRectangleRounded(area, 0.08f, 8, {4, 6, 14, 215});
    fonts.draw("Visor de la nave sonda", area.x + 16.0f, area.y + 10.0f, 17.0f, kMuted);
    beacon_.drawInset(resources().shipModel, {area.x + 16.0f, area.y + 34.0f, 268.0f, 116.0f}, probeLook());

    const float left = area.x + 16.0f, right = area.x + 284.0f, base = area.y + 178.0f;
    DrawLineEx({left, base}, {right, base}, 1.0f, Fade(kMuted, 0.5f));
    for (const FallingProbe::Pulse& pulse : probe_.history()) {
        const float ago = static_cast<float>(probe_.ownClock() - pulse.when);
        if (pulse.when < 0.0 || ago > kSpan) break;
        const float shift = static_cast<float>(pulse.shift);
        const float x = right - (right - left) * ago / kSpan;
        // Un mínimo de luz, para que la raya se distinga del panel.
        DrawLineEx({x, base}, {x, base - 20.0f}, 2.0f, Fade(Beacon::color(shift), std::max(Beacon::brightness(shift), 0.25f)));
    }
    fonts.draw("Pulsos vistos, últimos 20 s", left, base + 6.0f, 14.0f, kMuted);
}

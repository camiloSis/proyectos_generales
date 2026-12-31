#pragma once

#include <array>
#include <cstddef>

// Sonda que cae en línea recta a un agujero negro sin rotación, como si viniera del reposo muy
// lejos, vista por alguien quieto y lejano. Su velocidad es beta = sqrt(r_s / r); un intervalo
// dtau de su reloj se ve durar dtau / (1 - beta), y su luz llega con g = 1 - beta.
// Distancias en radios de Schwarzschild y tiempos en segundos. Un pulso por segundo de su reloj.
class FallingProbe {
public:
    // unit: segundos que tarda la luz en recorrer un radio.
    void release(double distance, double unit);
    void clear() { active_ = false; }
    void update(double dt);

    bool active() const { return active_; }
    // Lo que se ve en este instante.
    double distance() const;
    double shift() const;       // g
    double clock() const;       // el de la sonda
    double ownClock() const { return watched_; }
    double crossingClock() const;  // lo que marcará su reloj al cruzar, que nunca se ve
    int pulses() const { return pulses_; }
    // Entre los dos últimos pulsos vistos, y desde el último.
    double lastGap() const { return lastGap_; }
    double waiting() const { return watched_ - lastPulse_; }
    // Los últimos pulsos vistos: cuándo, en el reloj propio, y con qué g. El más reciente es el 0.
    struct Pulse {
        double when = -1.0;
        double shift = 0.0;
    };
    static constexpr std::size_t kHistory = 32;
    const std::array<Pulse, kHistory>& history() const { return history_; }
    // Verdadero en el cuadro en que llega un pulso.
    bool pulsed() const { return pulsed_; }

private:
    double root() const;  // raíz de la distancia

    // Logaritmo de root() - 1: junto al horizonte sigue bajando sin perder precisión.
    double depth_ = 0.0;
    double start_ = 1.0;  // root() al soltarla
    double unit_ = 1.0;
    double watched_ = 0.0;
    double lastPulse_ = 0.0, lastGap_ = 0.0;
    std::array<Pulse, kHistory> history_{};
    int pulses_ = 0;
    bool active_ = false, pulsed_ = false;
};

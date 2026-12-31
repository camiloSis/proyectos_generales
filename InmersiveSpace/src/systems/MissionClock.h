#pragma once

#include <algorithm>
#include <string>

// Tiempo de la partida para la nave y para quien se quedó en la Tierra, en segundos. Vive en
// Game: se conserva al cambiar de lugar.
class MissionClock {
public:
    // pace: segundos que pasan en la Tierra por cada uno de la nave.
    void advance(double seconds, double pace) {
        ship_ += seconds;
        earth_ += seconds * pace;
    }

    double ship() const { return ship_; }
    double earth() const { return earth_; }
    // Lo que envejeció de más la Tierra.
    double lost() const { return std::max(earth_ - ship_, 0.0); }

    // Las dos unidades más grandes: "42 días 14 h".
    static std::string describe(double seconds);

private:
    double ship_ = 0.0;
    double earth_ = 0.0;
};

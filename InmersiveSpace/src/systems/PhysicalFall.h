#pragma once

// Caída radial a un agujero negro sin rotación, partiendo del reposo muy lejos, medida con el
// reloj de quien cae: dr/dtau = -sqrt(r_s / r). Cruza el horizonte y acaba en la singularidad.
// Distancias en radios de Schwarzschild.
class PhysicalFall {
public:
    // Punto del diagrama de Penrose, en radianes. El horizonte futuro va de (0, 0) a (pi/2, pi/2)
    // y la singularidad es la recta y = pi/2.
    struct Point {
        double x = 0.0, y = 0.0;
    };
    static constexpr double kEnd = 0.06;  // donde se da por alcanzada la singularidad

    // unit: segundos que tarda la luz en recorrer un radio.
    void start(double distance, double unit);
    void stop() { active_ = false; }
    // Un cuadro, en segundos de pantalla. Cerca del agujero pasa a cámara lenta.
    void update(double dt);

    bool active() const { return active_; }
    bool finished() const { return distance() <= kEnd * 1.0001; }  // con margen para el redondeo
    double distance() const;
    double startDistance() const { return start_; }
    double clock() const { return clock_; }  // el de la nave desde que se soltó
    // Segundos de su reloj por cada uno de pantalla.
    double pace() const;

    // Coordenada nula entrante de esta caída a esa distancia; 0 al cruzar el horizonte. Es la
    // integral de dv/dtau = 1 / (1 + beta).
    static double advanced(double r);
    static Point diagram(double r) { return diagram(r, advanced(r)); }
    // De un suceso cualquiera, dentro o fuera: V = exp(v/2), U = (1 - r) exp(r) / V.
    static Point diagram(double r, double v);

private:
    double start_ = 1.0;
    double unit_ = 1.0;
    double clock_ = 0.0;
    bool active_ = false;
};

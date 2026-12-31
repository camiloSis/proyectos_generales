#pragma once

#include <vector>

#include "core/ShaderMaterial.h"
#include "raylib.h"

// Rejilla sin fin de habitaciones y haces de luz, con instancing. Todas son la misma, cada una
// en otro instante: a lo largo de cada eje el tiempo avanza a distinto paso.
class TimeGrid {
public:
    TimeGrid();
    ~TimeGrid();
    TimeGrid(const TimeGrid&) = delete;
    TimeGrid& operator=(const TimeGrid&) = delete;

    static constexpr Vector3 kSpacing{44.0f, 34.0f, 40.0f};
    static constexpr float kViewRadius = 330.0f;

    struct Cell {
        long long x, y, z;
        bool operator==(const Cell& o) const { return x == o.x && y == o.y && z == o.z; }
    };

    // hours: lo que avanza el calendario. seconds: lo que avanzan péndulos, pelotas y haces.
    void update(double hours, double seconds);
    void shift(Vector3 offset);

    Cell cellAt(Vector3 position) const;  // la más cercana
    Vector3 centerOf(const Cell& cell) const;
    double hoursAt(const Cell& cell) const;  // desde el comienzo del primer día

    void draw(const Camera3D& view);

private:
    void collectRooms(const Camera3D& view);
    void collectBeams(const Camera3D& view);

    struct Offset {
        int x, y, z;
        float distance;
    };
    Mesh near_{}, far_{}, beam_{};
    ShaderMaterial room_, light_;
    std::vector<Offset> around_;  // celdas a la vista, de cerca a lejos
    std::vector<Matrix> nearRooms_, farRooms_, beams_;
    double hours_;
    double seconds_ = 0.0;
    double origin_[3]{};
};

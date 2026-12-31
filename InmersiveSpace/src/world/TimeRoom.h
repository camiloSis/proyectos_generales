#pragma once

#include "raylib.h"

// Malla de la habitación del teseracto, hecha de piezas simples. Las tangentes guardan el eje
// de cada pieza y su número: timeroom.vs la mueve según el instante de la celda.
namespace timeroom {

inline constexpr Vector3 kHalf{12.0f, 7.0f, 10.0f};

// Piezas que cambian con el tiempo. Los números deben coincidir con timeroom.vs.
enum Part { Still, Pendulum, Ball, Plant, Door, Chair, HourHand, MinuteHand, Lamp, Plane, Window, Edge, FirstBook = 20 };
inline constexpr int kBooks = 8;

// full: con todos los objetos; si no, solo lo que se distingue de lejos.
Mesh load(bool full);

}  // namespace timeroom

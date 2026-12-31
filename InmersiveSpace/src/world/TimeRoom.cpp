#include "world/TimeRoom.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "raymath.h"
#include "world/MeshBuilder.h"

namespace {

using namespace timeroom;

constexpr Color kWood{126, 84, 52, 255}, kDarkWood{82, 54, 36, 255}, kWall{176, 160, 140, 255}, kCloth{70, 96, 128, 255};
constexpr Color kSheet{214, 206, 192, 255}, kMetal{150, 130, 90, 255}, kLeaf{74, 128, 62, 255}, kClay{168, 92, 60, 255};

void addShell(MeshBuilder& b) {
    b.part(Still);
    b.box({0.0f, -7.2f, 0.0f}, {24.0f, 0.4f, 20.0f}, kWood);
    // Pared del fondo, con la ventana entre x -1 y 7, y -2,5 y 4,5.
    b.box({-6.5f, 0.0f, -10.2f}, {11.0f, 14.0f, 0.4f}, kWall);
    b.box({9.5f, 0.0f, -10.2f}, {5.0f, 14.0f, 0.4f}, kWall);
    b.box({3.0f, -4.75f, -10.2f}, {8.0f, 4.5f, 0.4f}, kWall);
    b.box({3.0f, 5.75f, -10.2f}, {8.0f, 2.5f, 0.4f}, kWall);
    // Pared izquierda, con la puerta entre z 2 y 8.
    b.box({-12.2f, 0.0f, -4.0f}, {0.4f, 14.0f, 12.0f}, kWall);
    b.box({-12.2f, 0.0f, 9.0f}, {0.4f, 14.0f, 2.0f}, kWall);
    b.box({-12.2f, 5.0f, 5.0f}, {0.4f, 4.0f, 6.0f}, kWall);
    b.part(Window);
    b.quad({-1.0f, -2.5f, -10.35f}, {7.0f, -2.5f, -10.35f}, {7.0f, 4.5f, -10.35f}, {-1.0f, 4.5f, -10.35f}, WHITE);
    // Aristas del cuarto, que brillan.
    b.part(Edge);
    constexpr float kThin = 0.14f;
    for (const float s : {-1.0f, 1.0f}) {
        for (const float t : {-1.0f, 1.0f}) {
            b.box({0.0f, s * kHalf.y, t * kHalf.z}, {2.0f * kHalf.x, kThin, kThin}, {255, 205, 140, 255});
            b.box({s * kHalf.x, 0.0f, t * kHalf.z}, {kThin, 2.0f * kHalf.y, kThin}, {140, 225, 225, 255});
            b.box({s * kHalf.x, t * kHalf.y, 0.0f}, {kThin, kThin, 2.0f * kHalf.z}, {190, 170, 255, 255});
        }
    }
}

void addFurniture(MeshBuilder& b, bool full) {
    b.part(Still);
    b.box({8.6f, -5.9f, 3.0f}, {5.8f, 1.4f, 12.0f}, kDarkWood);
    b.box({8.6f, -4.8f, 3.0f}, {5.4f, 0.9f, 11.6f}, kSheet);
    b.box({8.6f, -4.55f, 5.0f}, {5.6f, 0.7f, 7.8f}, kCloth);
    b.box({3.0f, -3.3f, -7.6f}, {9.0f, 0.35f, 4.0f}, kDarkWood);
    b.part(Ball);
    b.ball({-3.0f, -6.0f, 3.0f}, 1.0f, {200, 58, 44, 255}, kSheet);
    b.part(Door, {-12.0f, 0.0f, 2.1f});
    b.box({-12.0f, -2.0f, 5.0f}, {0.3f, 9.9f, 5.8f}, kDarkWood);
    b.part(Lamp);
    b.prism({6.3f, -1.4f, -8.0f}, {6.3f, -0.1f, -8.0f}, 1.0f, 0.55f, 12, {255, 214, 150, 255});
    b.part(Plant, {-9.2f, -4.6f, -7.0f});
    b.prism({-9.2f, -4.6f, -7.0f}, {-9.2f, 1.4f, -7.0f}, 0.16f, 0.06f, 5, kLeaf);
    for (int i = 0; i < 11; ++i) {
        const float angle = 2.4f * static_cast<float>(i), height = -3.8f + 0.5f * static_cast<float>(i);
        const Matrix turn = MatrixMultiply(MatrixRotateZ(0.5f), MatrixRotateY(angle));
        const Vector3 reach = Vector3Transform({1.0f, 0.0f, 0.0f}, turn);
        const float size = 1.9f - 0.09f * static_cast<float>(i);
        b.box(Vector3{-9.2f, height, -7.0f} + reach * (size * 0.5f), {size, 0.05f, size * 0.42f}, kLeaf, turn);
    }
    for (int i = 0; i < kBooks; ++i) {
        constexpr Color kCovers[]{{150, 52, 44, 255}, {48, 84, 120, 255}, {196, 150, 62, 255}, {62, 104, 76, 255}};
        const float y = -2.9f + 0.45f * static_cast<float>(i);
        b.part(FirstBook + i, {0.4f, y - 0.22f, -7.6f});
        b.box({0.4f, y, -7.6f}, {2.0f - 0.07f * static_cast<float>(i), 0.42f, 1.5f}, kCovers[i % 4], MatrixRotateY(0.5f * std::sin(static_cast<float>(i) * 2.1f)));
    }
    if (!full) return;

    b.part(Still);
    for (const float x : {-1.2f, 7.2f}) {
        for (const float z : {-9.3f, -5.9f}) b.box({x, -5.2f, z}, {0.3f, 3.6f, 0.3f}, kDarkWood);
    }
    b.box({8.6f, -4.1f, -1.6f}, {4.0f, 0.8f, 1.8f}, WHITE);
    b.box({-3.0f, -6.97f, 2.5f}, {9.0f, 0.06f, 6.5f}, {122, 48, 44, 255});
    b.box({-3.0f, -6.93f, 2.5f}, {7.6f, 0.04f, 5.1f}, {176, 132, 88, 255});
    b.box({3.0f, 1.0f, -10.0f}, {0.2f, 7.0f, 0.3f}, kSheet);
    b.box({3.0f, 1.0f, -10.0f}, {8.0f, 0.2f, 0.3f}, kSheet);
    b.box({3.0f, -2.6f, -9.7f}, {8.8f, 0.25f, 0.9f}, kSheet);
    b.prism({6.3f, -3.1f, -8.0f}, {6.3f, -2.9f, -8.0f}, 0.7f, 0.6f, 12, kMetal);
    b.prism({6.3f, -2.9f, -8.0f}, {6.3f, -1.4f, -8.0f}, 0.09f, 0.09f, 6, kMetal);
    b.prism({-9.2f, -7.0f, -7.0f}, {-9.2f, -4.6f, -7.0f}, 0.9f, 1.35f, 12, kClay);
    // Cuadro en la pared izquierda.
    b.box({-11.9f, 1.8f, -4.5f}, {0.2f, 4.0f, 5.4f}, kDarkWood);
    b.box({-11.78f, 1.8f, -4.5f}, {0.1f, 3.3f, 4.7f}, {58, 96, 112, 255});
    b.prism({-11.75f, 2.3f, -3.6f}, {-11.68f, 2.3f, -3.6f}, 0.7f, 0.7f, 14, {232, 190, 110, 255});
    // Reloj de pared.
    b.box({-6.0f, 1.2f, -9.8f}, {3.2f, 8.2f, 0.5f}, kDarkWood);
    b.prism({-6.0f, 3.6f, -9.55f}, {-6.0f, 3.6f, -9.40f}, 1.35f, 1.35f, 22, kSheet);
    for (int i = 0; i < 12; ++i) {
        const float a = PI * static_cast<float>(i) / 6.0f;
        b.box({-6.0f + 1.12f * std::sin(a), 3.6f + 1.12f * std::cos(a), -9.38f}, {0.07f, 0.22f, 0.04f}, BLACK, MatrixRotateZ(-a));
    }
    b.part(HourHand, {-6.0f, 3.6f, -9.33f});
    b.box({-6.0f, 3.95f, -9.33f}, {0.13f, 0.8f, 0.04f}, BLACK);
    b.part(MinuteHand, {-6.0f, 3.6f, -9.28f});
    b.box({-6.0f, 4.1f, -9.28f}, {0.08f, 1.1f, 0.04f}, BLACK);
    b.part(Pendulum, {-6.0f, 1.9f, -9.35f});
    b.box({-6.0f, 0.2f, -9.35f}, {0.08f, 3.4f, 0.06f}, kMetal);
    b.prism({-6.0f, -1.5f, -9.42f}, {-6.0f, -1.5f, -9.26f}, 0.55f, 0.55f, 16, {224, 180, 84, 255});
    // Silla.
    b.part(Chair, {3.0f, -7.0f, -3.8f});
    b.box({3.0f, -4.7f, -3.8f}, {2.6f, 0.3f, 2.6f}, kWood);
    b.box({3.0f, -2.9f, -2.6f}, {2.6f, 3.4f, 0.25f}, kWood);
    for (const float x : {1.9f, 4.1f}) {
        for (const float z : {-4.9f, -2.7f}) b.box({x, -5.9f, z}, {0.25f, 2.2f, 0.25f}, kDarkWood);
    }
    // Avión de papel: dos alas y la quilla.
    b.part(Plane);
    for (const float s : {-1.0f, 1.0f}) {
        b.quad({0.0f, 0.0f, 1.1f}, {s * 0.9f, 0.25f, -0.9f}, {s * 0.12f, 0.0f, -0.9f}, {0.0f, 0.0f, 1.1f}, WHITE);
        b.quad({0.0f, 0.0f, 1.1f}, {s * 0.12f, 0.0f, -0.9f}, {0.0f, -0.4f, -0.9f}, {0.0f, 0.0f, 1.1f}, kSheet);
    }
}

}  // namespace

Mesh timeroom::load(bool full) {
    MeshBuilder builder;
    addShell(builder);
    addFurniture(builder, full);
    return builder.upload();
}

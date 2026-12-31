#pragma once

#include <vector>

#include "raylib.h"
#include "raymath.h"

// Construye mallas con piezas simples de caras planas. Cada vértice lleva en la tangente un
// punto y un número, que el shader usa a su manera.
class MeshBuilder {
public:
    // Número y punto de lo que se agregue después.
    void part(int number, Vector3 pivot = {}) {
        part_ = static_cast<float>(number);
        pivot_ = pivot;
    }

    void quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color color);
    void box(Vector3 center, Vector3 size, Color color, Matrix turn = MatrixIdentity());
    // Tronco de cono a lo largo de un eje.
    void prism(Vector3 from, Vector3 to, float r0, float r1, int sides, Color color);
    // Caja con todas las aristas achaflanadas. half: medio tamaño a lo largo de cada eje.
    void casing(Vector3 center, const Vector3 (&axes)[3], Vector3 half, float bevel, Color color);
    // Con dos franjas de otro color.
    void ball(Vector3 center, float radius, Color color, Color stripe);

    Mesh upload() const;

private:
    struct Point {
        Vector3 position, normal;
        Vector4 motion;
        Color color;
    };
    void vertex(Vector3 position, Vector3 normal, Color color);

    std::vector<Point> points_;
    Vector3 pivot_{};
    float part_ = 0.0f;
};

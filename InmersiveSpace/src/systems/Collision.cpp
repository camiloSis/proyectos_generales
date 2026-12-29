#include "systems/Collision.h"

#include <cmath>

#include "raymath.h"

namespace collision {

float sweepSphere(Vector3 start, Vector3 end, Vector3 center, float radius) {
    const Vector3 path = end - start;
    const Vector3 toStart = start - center;
    const float c = Vector3DotProduct(toStart, toStart) - radius * radius;
    if (c <= 0.0f) return 0.0f;  // ya empieza dentro

    const float a = Vector3DotProduct(path, path);
    const float b = Vector3DotProduct(toStart, path);
    if (a <= 0.0f || b >= 0.0f) return -1.0f;  // quieto o alejándose
    const float discriminant = b * b - a * c;
    if (discriminant < 0.0f) return -1.0f;
    const float t = (-b - std::sqrt(discriminant)) / a;
    return t <= 1.0f ? t : -1.0f;
}

}  // namespace collision

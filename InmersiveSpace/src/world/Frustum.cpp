#include "world/Frustum.h"

#include <cmath>

#include "raymath.h"
#include "rlgl.h"

float currentAspect() {
    const Matrix projection = rlGetMatrixProjection();
    return projection.m5 / projection.m0;
}

bool sphereInView(const Camera3D& view, float aspect, Vector3 center, float radius) {
    const Vector3 forward = Vector3Normalize(view.target - view.position);
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, view.up));
    const Vector3 up = Vector3CrossProduct(right, forward);
    const Vector3 offset = center - view.position;
    const float depth = Vector3DotProduct(offset, forward);
    if (depth < -radius) return false;
    const float tall = std::tan(view.fovy * DEG2RAD * 0.5f);
    const auto inside = [&](float side, float slope) {
        return std::fabs(side) - depth * slope <= radius * std::sqrt(1.0f + slope * slope);
    };
    return inside(Vector3DotProduct(offset, right), tall * aspect) && inside(Vector3DotProduct(offset, up), tall);
}

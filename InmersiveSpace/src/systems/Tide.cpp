#include "systems/Tide.h"

#include <algorithm>
#include <cmath>

namespace tide {

float stretch(float closeness, float softness, float limit) {
    // La marea crece con el cubo de la cercanía.
    return std::min(1.0f + softness * closeness * closeness * closeness, limit);
}

Matrix deformation(Vector3 axis, float stretch) {
    const float across = 1.0f / std::sqrt(stretch);
    const float extra = stretch - across;
    Matrix m{};
    m.m0 = across + extra * axis.x * axis.x;
    m.m5 = across + extra * axis.y * axis.y;
    m.m10 = across + extra * axis.z * axis.z;
    m.m1 = m.m4 = extra * axis.x * axis.y;
    m.m2 = m.m8 = extra * axis.x * axis.z;
    m.m6 = m.m9 = extra * axis.y * axis.z;
    m.m15 = 1.0f;
    return m;
}

}  // namespace tide

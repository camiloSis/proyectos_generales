#include "world/TimeGrid.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"
#include "rlgl.h"
#include "world/Frustum.h"
#include "world/TimeRoom.h"

namespace {

constexpr float kDetailRadius = 135.0f;  // más lejos basta la malla simple
constexpr float kBeamRadius = 250.0f;
constexpr int kBeamSteps = 64;
constexpr double kStartHours = 11.0 * 24.0 + 16.0;  // día 12, 16:00
// Cuánto avanza el tiempo al pasar a la celda siguiente en cada eje.
constexpr double kHoursPerCell[3]{1.0, 24.0, 1.0 / 6.0};
constexpr double kSecondsPerCell[3]{0.45, 0.8, 0.2};
constexpr double kCycle = 80.0;  // segundos; múltiplo de todos los periodos de timeroom.vs
constexpr double kPulse = 60.0;  // separación de los pulsos de luz

double wrap(double value, double size) {
    return value - std::floor(value / size) * size;
}

Mesh makeBeam() {
    // Una cinta: el shader la orienta hacia la cámara.
    Mesh mesh{};
    mesh.triangleCount = kBeamSteps * 2;
    mesh.vertexCount = kBeamSteps * 6;
    mesh.vertices = static_cast<float*>(MemAlloc(static_cast<unsigned int>(mesh.vertexCount) * 3 * sizeof(float)));
    float* v = mesh.vertices;
    for (int i = 0; i < kBeamSteps; ++i) {
        const float a = -1.0f + 2.0f * static_cast<float>(i) / kBeamSteps, b = -1.0f + 2.0f * static_cast<float>(i + 1) / kBeamSteps;
        const float corners[6][2] = {{a, -1}, {b, -1}, {b, 1}, {a, -1}, {b, 1}, {a, 1}};
        for (const auto& corner : corners) {
            *v++ = corner[0];
            *v++ = corner[1];
            *v++ = 0.0f;
        }
    }
    UploadMesh(&mesh, false);
    return mesh;
}

float component(Vector3 v, int axis) {
    return axis == 0 ? v.x : axis == 1 ? v.y : v.z;
}

}  // namespace

TimeGrid::TimeGrid()
    : near_(timeroom::load(true)), far_(timeroom::load(false)), beam_(makeBeam()), room_("timeroom", "timeroom"),
      light_("timebeam", "timebeam"), hours_(kStartHours) {
    const int nx = static_cast<int>(kViewRadius / kSpacing.x) + 1, ny = static_cast<int>(kViewRadius / kSpacing.y) + 1;
    const int nz = static_cast<int>(kViewRadius / kSpacing.z) + 1;
    for (int x = -nx; x <= nx; ++x) {
        for (int y = -ny; y <= ny; ++y) {
            for (int z = -nz; z <= nz; ++z) {
                const float d = Vector3Length(Vector3{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)} * kSpacing);
                if (d < kViewRadius + 20.0f) around_.push_back({x, y, z, d});
            }
        }
    }
    // De cerca a lejos: lo tapado se descarta antes de sombrearlo.
    std::sort(around_.begin(), around_.end(), [](const Offset& a, const Offset& b) { return a.distance < b.distance; });
    nearRooms_.reserve(around_.size());
    farRooms_.reserve(around_.size());
    beams_.reserve(4096);
}

TimeGrid::~TimeGrid() {
    for (const Mesh& mesh : {near_, far_, beam_}) UnloadMesh(mesh);
}

void TimeGrid::update(double hours, double seconds) {
    hours_ += hours;
    seconds_ += seconds;
}

void TimeGrid::shift(Vector3 offset) {
    for (int i = 0; i < 3; ++i) origin_[i] -= static_cast<double>(component(offset, i));
}

TimeGrid::Cell TimeGrid::cellAt(Vector3 position) const {
    const auto nearest = [&](int axis) {
        return std::llround((static_cast<double>(component(position, axis)) + origin_[axis]) / static_cast<double>(component(kSpacing, axis)));
    };
    return {nearest(0), nearest(1), nearest(2)};
}

Vector3 TimeGrid::centerOf(const Cell& cell) const {
    return {static_cast<float>(static_cast<double>(cell.x) * static_cast<double>(kSpacing.x) - origin_[0]),
            static_cast<float>(static_cast<double>(cell.y) * static_cast<double>(kSpacing.y) - origin_[1]),
            static_cast<float>(static_cast<double>(cell.z) * static_cast<double>(kSpacing.z) - origin_[2])};
}

double TimeGrid::hoursAt(const Cell& cell) const {
    // Hacia el fondo (-z) también se avanza en el tiempo.
    return hours_ + static_cast<double>(cell.x) * kHoursPerCell[0] + static_cast<double>(cell.y) * kHoursPerCell[1] -
           static_cast<double>(cell.z) * kHoursPerCell[2];
}

void TimeGrid::collectRooms(const Camera3D& view) {
    nearRooms_.clear();
    farRooms_.clear();
    const float aspect = currentAspect();
    const Cell middle = cellAt(view.position);
    const float reach = Vector3Length(timeroom::kHalf) + 1.0f;
    for (const Offset& o : around_) {
        const Cell cell{middle.x + o.x, middle.y + o.y, middle.z + o.z};
        const Vector3 center = centerOf(cell);
        const float distance = Vector3Distance(center, view.position);
        if (distance - reach > kViewRadius || !sphereInView(view, aspect, center, reach)) continue;
        const double hours = hoursAt(cell);
        const double seconds = seconds_ + static_cast<double>(cell.x) * kSecondsPerCell[0] +
                               static_cast<double>(cell.y) * kSecondsPerCell[1] - static_cast<double>(cell.z) * kSecondsPerCell[2];
        // La matriz no transforma: lleva los datos de la instancia (ver timeroom.vs).
        Matrix data{};
        data.m0 = static_cast<float>(wrap(hours, 24.0));
        data.m1 = static_cast<float>(wrap(hours / 24.0, 16.0) / 16.0);  // la planta crece en 16 días
        data.m2 = static_cast<float>(std::floor(wrap(hours / 24.0, static_cast<double>(timeroom::kBooks) + 1.0)));
        data.m3 = static_cast<float>(wrap(seconds, kCycle));
        data.m12 = center.x;
        data.m13 = center.y;
        data.m14 = center.z;
        (distance < kDetailRadius ? nearRooms_ : farRooms_).push_back(data);
    }
}

void TimeGrid::collectBeams(const Camera3D& view) {
    beams_.clear();
    const Cell middle = cellAt(view.position);
    const Vector3 center = centerOf(middle);
    // Por las esquinas de los cuartos pasan haces que los unen con los demás instantes.
    for (int axis = 0; axis < 3; ++axis) {
        const int a = (axis + 1) % 3, b = (axis + 2) % 3;
        const float sa = component(kSpacing, a), sb = component(kSpacing, b);
        const int na = static_cast<int>(kBeamRadius / sa) + 1, nb = static_cast<int>(kBeamRadius / sb) + 1;
        for (int i = -na; i <= na; ++i) {
            for (int j = -nb; j <= nb; ++j) {
                for (int corner = 0; corner < 4; ++corner) {
                    float place[3]{center.x, center.y, center.z};
                    place[axis] = component(view.position, axis);
                    place[a] += static_cast<float>(i) * sa + ((corner & 1) != 0 ? 1.0f : -1.0f) * component(timeroom::kHalf, a);
                    place[b] += static_cast<float>(j) * sb + ((corner & 2) != 0 ? 1.0f : -1.0f) * component(timeroom::kHalf, b);
                    const Vector3 at{place[0], place[1], place[2]};
                    if (Vector3Distance(at, view.position) > kBeamRadius || beams_.size() == beams_.capacity()) continue;
                    // Cada haz conserva su ritmo aunque cambie la celda central.
                    const long long row = (a == 0 ? middle.x : a == 1 ? middle.y : middle.z) + i;
                    const long long column = (b == 0 ? middle.x : b == 1 ? middle.y : middle.z) + j;
                    const double seed = wrap(static_cast<double>(row) * 0.618 + static_cast<double>(column) * 0.414 + corner * 0.27, 1.0);
                    Matrix data{};
                    data.m0 = static_cast<float>(axis);
                    data.m1 = static_cast<float>(seed);
                    data.m12 = at.x;
                    data.m13 = at.y;
                    data.m14 = at.z;
                    beams_.push_back(data);
                }
            }
        }
    }
}

void TimeGrid::draw(const Camera3D& view) {
    if (!room_.ready() || !light_.ready()) return;
    collectRooms(view);
    collectBeams(view);
    rlDrawRenderBatchActive();
    room_.set("eye", view.position);
    room_.set("viewRadius", kViewRadius);
    rlDisableBackfaceCulling();
    room_.drawInstanced(near_, nearRooms_);
    room_.drawInstanced(far_, farRooms_);

    light_.set("eye", view.position);
    light_.set("reach", kBeamRadius);
    light_.set("origin", Vector3{static_cast<float>(wrap(origin_[0], kPulse)), static_cast<float>(wrap(origin_[1], kPulse)),
                                 static_cast<float>(wrap(origin_[2], kPulse))});
    light_.set("flow", static_cast<float>(wrap(seconds_ * 0.25, 1.0)));
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    light_.drawInstanced(beam_, beams_);
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    EndBlendMode();
    rlEnableBackfaceCulling();
}

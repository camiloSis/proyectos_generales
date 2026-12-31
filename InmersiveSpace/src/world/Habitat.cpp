#include "world/Habitat.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <string>

#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"
#include "world/MeshBuilder.h"

namespace {

using namespace habitat;

// Deben coincidir con habitat.fs.
enum Material { Plain, Ground, Leaf, Net, Lamp, Pane };

constexpr Color kWhite{226, 226, 220, 255}, kSteel{138, 146, 156, 255}, kDark{62, 68, 78, 255}, kWood{120, 86, 58, 255};
constexpr Color kGreen{30, 74, 56, 255}, kYellow{242, 200, 40, 255}, kGlass{70, 110, 140, 255}, kLight{255, 244, 224, 255};
constexpr Color kRoofs[]{{150, 72, 54, 255}, {96, 108, 122, 255}, {128, 92, 66, 255}};
constexpr Color kWalls[]{{222, 208, 184, 255}, {196, 208, 214, 255}, {216, 190, 168, 255}, {206, 214, 190, 255}};
constexpr Color kLeaves[]{{62, 112, 48, 255}, {84, 128, 52, 255}, {48, 96, 52, 255}};

constexpr float kBase = 27.43f;    // 90 pies entre bases
constexpr float kMound = 18.44f;   // 60 pies y 6 pulgadas
constexpr float kWindow = 30.0f;   // radio del ventanal de los extremos
constexpr float kLampRadius = 0.7f, kLampEnd = 40.0f;
constexpr std::size_t kMaxSpots = 48;  // el mismo que en habitat.fs

// Cosa construida, como un cilindro de pie; para choques y sombras.
struct Spot {
    float arc, z, radius, height, shade;
};

// Tramo de valla en arco alrededor de la base del bateador.
struct Fence {
    float radius, middle, half, height;  // ángulos en radianes; 0 es hacia el campo
};
constexpr Fence kFences[]{{95.0f, 0.0f, 0.70f, 2.6f}, {13.0f, PI, 0.95f, 6.0f}};

constexpr Vector2 kHouses[]{{-34, -52}, {-34, 52}, {-60, -20}, {-60, 20}, {-60, -56}, {-60, 56}, {-94, -20}, {-94, 20},
                            {-94, -54}, {-94, 54}, {-128, -22}, {-128, 22}, {-128, -56}, {-128, 56}, {118, -58}, {118, 58}};
constexpr float kHouseReach = 5.2f, kHouseHeight = 6.0f;

const std::vector<Spot>& spots() {
    static const std::vector<Spot> all = [] {
        std::vector<Spot> list;
        for (const Vector2 h : kHouses) list.push_back({h.x, h.y, kHouseReach, kHouseHeight, 1.35f});
        std::mt19937 rng(config::kSeed + 50);
        std::uniform_real_distribution<float> arc(-152.0f, -20.0f), axis(-70.0f, 70.0f);
        for (int tries = 0; list.size() < kMaxSpots && tries < 4000; ++tries) {
            const Vector2 at{tries % 6 == 0 ? arc(rng) + 255.0f : arc(rng), axis(rng)};
            // Ni en los caminos, ni en el campo, ni junto a otra cosa.
            bool free = std::fabs(at.y) > 4.0f && std::fabs(std::fabs(at.y) - 38.0f) > 4.0f && Vector2Length(at) > 24.0f;
            if (at.x > 0.0f) free = free && Vector2Length(at) > 102.0f;
            for (const Spot& s : list) free = free && std::hypot(s.arc - at.x, s.z - at.y) > (s.radius > 1.0f ? 9.5f : 6.0f);
            if (free) list.push_back({at.x, at.y, 0.4f, 3.4f, 6.5f});
        }
        return list;
    }();
    return all;
}

float wrapArc(float arc) {
    constexpr float kAround = 2.0f * PI * kRadius;
    return arc - kAround * std::round(arc / kAround);
}

float wrapAngle(float angle) {
    return std::remainder(angle, 2.0f * PI);
}

// Sitio donde se construye algo: sus piezas son rectas, apoyadas en el plano tangente.
struct Site {
    Vector3 origin, axes[3];
    Site(float arc, float z, float heading = 0.0f) : origin(roll({arc, 0.0f, z})) {
        const Axes a = axesAt(arc);
        const float c = std::cos(heading), s = std::sin(heading);
        axes[0] = a.around * c + Vector3{0.0f, 0.0f, s};
        axes[1] = a.up;
        axes[2] = Vector3{0.0f, 0.0f, c} - a.around * s;
    }
    Vector3 at(float x, float y, float z) const { return origin + axes[0] * x + axes[1] * y + axes[2] * z; }
};

void addShell(MeshBuilder& b) {
    constexpr int kSides = 192;
    const auto rim = [](int i, float radius, float z) {
        const float a = 2.0f * PI * static_cast<float>(i) / static_cast<float>(kSides);
        return Vector3{radius * std::sin(a), -radius * std::cos(a), z};
    };
    for (int i = 0; i < kSides; ++i) {
        b.part(Ground);
        b.quad(rim(i, kRadius, -kHalfLength), rim(i + 1, kRadius, -kHalfLength), rim(i + 1, kRadius, kHalfLength), rim(i, kRadius, kHalfLength), WHITE);
        for (const float end : {-1.0f, 1.0f}) {
            const float z = end * kHalfLength;
            b.part(Plain);
            const bool rib = i % 16 == 0;
            b.quad(rim(i, kWindow, z), rim(i + 1, kWindow, z), rim(i + 1, kRadius + 0.2f, z), rim(i, kRadius + 0.2f, z), rib ? kSteel : Color{176, 184, 190, 255});
            for (const float r : {kWindow, kWindow * 0.5f}) {
                b.quad(rim(i, r - 0.4f, z - end * 0.8f), rim(i + 1, r - 0.4f, z - end * 0.8f), rim(i + 1, r + 0.4f, z - end * 0.8f), rim(i, r + 0.4f, z - end * 0.8f), kSteel);
                b.quad(rim(i, r - 0.4f, z), rim(i + 1, r - 0.4f, z), rim(i + 1, r - 0.4f, z - end * 0.8f), rim(i, r - 0.4f, z - end * 0.8f), kDark);
            }
            b.part(Lamp);
            b.quad(rim(i, 42.0f, z - end * 0.1f), rim(i + 1, 42.0f, z - end * 0.1f), rim(i + 1, 42.6f, z - end * 0.1f), rim(i, 42.6f, z - end * 0.1f), kLight);
        }
    }
    b.part(Plain);
    for (int i = 0; i < 8; ++i) {
        const Vector3 out = rim(i * kSides / 8, 1.0f, 0.0f);
        for (const float end : {-1.0f, 1.0f}) {
            const Vector3 z{0.0f, 0.0f, end * (kHalfLength - 0.4f)};
            b.prism(z + out * 1.0f, z + out * kWindow, 0.3f, 0.3f, 6, kSteel);
        }
    }
    // Lámpara a lo largo del eje, más corta por el lado desde donde se mira.
    b.part(Lamp);
    b.prism({0.0f, 0.0f, -kHalfLength + 1.0f}, {0.0f, 0.0f, kLampEnd}, kLampRadius, kLampRadius, 16, kLight);
    b.part(Plain);
    b.prism({0.0f, 0.0f, -kHalfLength - 0.2f}, {0.0f, 0.0f, -kHalfLength + 1.0f}, 1.4f, 1.0f, 16, kSteel);
    b.prism({0.0f, 0.0f, kLampEnd}, {0.0f, 0.0f, kLampEnd + 1.0f}, 0.9f, 0.6f, 16, kSteel);
    for (const float z : {-40.0f, 38.0f}) {
        for (int i = 0; i < 3; ++i) {
            const Vector3 out = rim(i * kSides / 3 + 100, 1.0f, 0.0f);  // tirantes, lejos del campo
            b.prism(Vector3{0.0f, 0.0f, z} + out * 0.6f, Vector3{0.0f, 0.0f, z} + out * kRadius, 0.09f, 0.09f, 6, kSteel);
        }
    }
}

void addHouse(MeshBuilder& b, Vector2 where, int number) {
    const Site s(where.x, where.y, number % 2 == 0 ? 0.0f : PI * 0.5f);
    const Color wall = kWalls[number % 4], roof = kRoofs[number % 3];
    b.part(Plain);
    b.casing(s.at(0.0f, 1.5f, 0.0f), s.axes, {4.2f, 1.7f, 3.0f}, 0.06f, wall);
    // Tejado a dos aguas con alero.
    const float low = 3.05f, high = 5.2f, x = 4.7f, z = 3.6f;
    for (const float side : {-1.0f, 1.0f}) {
        b.quad(s.at(-x, low, side * z), s.at(x, low, side * z), s.at(x, high, 0.0f), s.at(-x, high, 0.0f), roof);
        b.quad(s.at(-x, low - 0.2f, side * z), s.at(x, low - 0.2f, side * z), s.at(x, low, side * z), s.at(-x, low, side * z), kWhite);
        b.quad(s.at(side * 4.2f, low, -3.1f), s.at(side * 4.2f, low, 3.1f), s.at(side * 4.2f, high - 0.25f, 0.0f), s.at(side * 4.2f, high - 0.25f, 0.0f), wall);
        b.casing(s.at(0.0f, 1.1f, side * 3.02f), s.axes, {0.55f, 1.1f, 0.06f}, 0.03f, kWood);
        for (const float at : {-2.6f, 2.6f}) {
            b.casing(s.at(at, 1.7f, side * 3.02f), s.axes, {0.85f, 0.7f, 0.05f}, 0.03f, kWhite);
            b.part(Pane);
            b.casing(s.at(at, 1.7f, side * 3.06f), s.axes, {0.72f, 0.57f, 0.04f}, 0.02f, kGlass);
            b.part(Plain);
        }
    }
    b.quad(s.at(-x, low, -z), s.at(x, low, -z), s.at(x, low, z), s.at(-x, low, z), kWhite);
    b.casing(s.at(2.6f, 5.0f, 0.9f), s.axes, {0.35f, 0.9f, 0.35f}, 0.05f, roof);
}

void addTree(MeshBuilder& b, const Spot& spot, int number) {
    const Site s(spot.arc, spot.z, static_cast<float>(number) * 2.4f);
    const float size = 0.85f + 0.3f * std::sin(static_cast<float>(number) * 1.7f);
    b.part(Plain);
    b.prism(s.at(0.0f, -0.1f, 0.0f), s.at(0.1f, 3.0f * size, 0.0f), 0.28f, 0.16f, 8, kWood);
    b.part(Leaf);
    const Color leaf = kLeaves[number % 3];
    b.ball(s.at(0.0f, 4.4f * size, 0.0f), 1.9f * size, leaf, leaf);
    b.ball(s.at(1.2f * size, 3.6f * size, 0.5f), 1.3f * size, leaf, leaf);
    b.ball(s.at(-0.9f * size, 3.7f * size, -0.9f), 1.4f * size, leaf, leaf);
}

void addFence(MeshBuilder& b, const Fence& f, bool net) {
    const int posts = static_cast<int>(f.radius * f.half * 2.0f / (net ? 2.2f : 2.6f));
    const auto at = [&](int i) {
        const float a = f.middle - f.half + 2.0f * f.half * static_cast<float>(i) / static_cast<float>(posts);
        return Vector2{f.radius * std::cos(a), f.radius * std::sin(a)};
    };
    for (int i = 0; i <= posts; ++i) {
        const Vector2 p = at(i), q = at(std::min(i + 1, posts));
        b.part(Plain);
        const float thick = net ? 0.07f : 0.05f;
        b.prism(roll({p.x, -0.1f, p.y}), roll({p.x, f.height + 0.05f, p.y}), thick, thick, 6, net ? kDark : kYellow);
        if (i == posts) break;
        b.part(net ? Net : Plain);
        b.quad(roll({p.x, 0.0f, p.y}), roll({q.x, 0.0f, q.y}), roll({q.x, f.height, q.y}), roll({p.x, f.height, p.y}), net ? kSteel : kGreen);
        b.part(Plain);
        b.prism(roll({p.x, f.height, p.y}), roll({q.x, f.height, q.y}), 0.06f, 0.06f, 6, net ? kDark : kYellow);
    }
}

void addField(MeshBuilder& b) {
    addFence(b, kFences[0], false);
    addFence(b, kFences[1], true);
    b.part(Plain);
    const float d = kBase / std::sqrt(2.0f);
    for (const Vector2 base : {Vector2{d, d}, Vector2{2.0f * d, 0.0f}, Vector2{d, -d}}) {
        const Site s(base.x, base.y, PI * 0.25f);
        b.casing(s.at(0.0f, 0.03f, 0.0f), s.axes, {0.23f, 0.05f, 0.23f}, 0.02f, WHITE);
    }
    const Site plate(0.0f, 0.0f), rubber(kMound, 0.0f);
    b.casing(plate.at(0.0f, 0.0f, 0.0f), plate.axes, {0.22f, 0.03f, 0.22f}, 0.01f, WHITE);
    b.casing(rubber.at(0.0f, 0.02f, 0.0f), rubber.axes, {0.08f, 0.04f, 0.3f}, 0.01f, WHITE);
    for (const float side : {-1.0f, 1.0f}) {
        // Poste que marca el fin de la línea de falta, y banquillo.
        const Site pole(95.0f * std::sqrt(0.5f), side * 95.0f * std::sqrt(0.5f));
        b.prism(pole.at(0.0f, 0.0f, 0.0f), pole.at(0.0f, 11.0f, 0.0f), 0.1f, 0.1f, 8, kYellow);
        const Site bench(9.0f, side * 26.0f, side * PI * 0.25f);
        b.casing(bench.at(0.0f, 0.45f, side * 0.4f), bench.axes, {4.0f, 0.06f, 0.25f}, 0.02f, kWood);
        b.casing(bench.at(0.0f, 1.2f, side * 1.2f), bench.axes, {4.6f, 1.25f, 0.08f}, 0.03f, kGreen);
        b.casing(bench.at(0.0f, 2.45f, side * 0.4f), bench.axes, {4.8f, 0.07f, 1.1f}, 0.03f, kWhite);
        for (const float x : {-4.4f, 4.4f}) b.prism(bench.at(x, 0.0f, side * -0.5f), bench.at(x, 2.45f, side * -0.5f), 0.05f, 0.05f, 6, kSteel);
    }
}

Mesh makeShell() {
    MeshBuilder b;
    addShell(b);
    addField(b);
    int number = 0;
    for (const Vector2 h : kHouses) addHouse(b, h, number++);
    for (const Spot& s : spots()) {
        if (s.radius < 1.0f) addTree(b, s, number++);
    }
    return b.upload();
}

// De pie en el origen, mirando hacia +x.
Mesh makePerson() {
    MeshBuilder b;
    b.part(Plain);
    constexpr Color kShirt{214, 72, 48, 255}, kTrousers{226, 226, 226, 255}, kSkin{178, 128, 96, 255}, kCap{40, 60, 120, 255};
    for (const float side : {-1.0f, 1.0f}) {
        b.prism({0.0f, 0.0f, side * 0.13f}, {0.0f, 0.88f, side * 0.1f}, 0.08f, 0.11f, 8, kTrousers);
        b.prism({0.0f, 1.42f, side * 0.24f}, {0.16f, 0.98f, side * 0.33f}, 0.06f, 0.05f, 8, kSkin);
    }
    b.prism({0.0f, 0.86f, 0.0f}, {0.0f, 1.48f, 0.0f}, 0.18f, 0.24f, 10, kShirt);
    b.ball({0.02f, 1.63f, 0.0f}, 0.12f, kSkin, kSkin);
    b.prism({0.02f, 1.67f, 0.0f}, {0.02f, 1.77f, 0.0f}, 0.13f, 0.1f, 10, kCap);
    b.box({0.16f, 1.68f, 0.0f}, {0.16f, 0.02f, 0.18f}, kCap);
    return b.upload();
}

}  // namespace

namespace habitat {

Axes axesAt(float arc) {
    const float a = arc / kRadius;
    return {{std::cos(a), std::sin(a), 0.0f}, {-std::sin(a), std::cos(a), 0.0f}};
}

Vector3 roll(Vector3 place) {
    const Vector3 up = axesAt(place.x).up;
    const float r = kRadius - place.y;
    return {-up.x * r, -up.y * r, place.z};
}

Vector3 unroll(Vector3 point) {
    return {kRadius * std::atan2(point.x, -point.y), kRadius - std::hypot(point.x, point.y), point.z};
}

Vector3 turn(Vector3 v, double angle) {
    const float c = static_cast<float>(std::cos(angle)), s = static_cast<float>(std::sin(angle));
    return {v.x * c - v.y * s, v.x * s + v.y * c, v.z};
}

float gravity(float arcSpeed) {
    const float speed = kSpin * kRadius + arcSpeed;
    return speed * speed / kRadius / kEarthGravity;
}

bool touches(Vector3 place, float radius, Touch& touch) {
    touch = {};
    const auto deeper = [&](Vector3 normal, float depth, bool ground) {
        if (depth > touch.depth) touch = {normal, depth, ground};
    };
    deeper({0.0f, 1.0f, 0.0f}, radius - place.y, true);
    deeper({0.0f, 0.0f, place.z > 0.0f ? -1.0f : 1.0f}, std::fabs(place.z) + radius - kHalfLength + 0.8f, false);
    if (place.z < kLampEnd) deeper({0.0f, -1.0f, 0.0f}, kLampRadius + radius - (kRadius - place.y), false);
    for (const Spot& s : spots()) {
        const float dx = wrapArc(place.x - s.arc), dz = place.z - s.z;
        const float distance = std::hypot(dx, dz);
        const float depth = s.radius + radius - distance;
        const float over = s.height + radius - place.y;
        if (depth <= 0.0f || over <= 0.0f || distance < 1e-4f) continue;
        const Vector3 out{dx / distance, 0.0f, dz / distance};
        // Desde arriba, la salida más corta es el tejado; inclinado, para que no se quede ahí.
        if (over < depth) {
            deeper(Vector3Normalize(out * 0.5f + Vector3{0.0f, 1.0f, 0.0f}), over, false);
        } else {
            deeper(out, depth, false);
        }
    }
    const float distance = std::hypot(place.x, place.z);
    for (const Fence& f : kFences) {
        const float off = distance - f.radius;
        const float depth = 0.15f + radius - std::fabs(off);
        if (depth <= 0.0f || place.y > f.height) continue;
        if (std::fabs(wrapAngle(std::atan2(place.z, place.x) - f.middle)) > f.half) continue;
        const float side = (off > 0.0f ? 1.0f : -1.0f) / distance;
        deeper({place.x * side, 0.0f, place.z * side}, depth, false);
    }
    return touch.depth > 0.0f;
}

}  // namespace habitat

Habitat::Habitat() : shell_(makeShell()), person_(makePerson()), paint_("habitat", "habitat") {
    int i = 0;
    for (const Spot& s : spots()) {
        paint_.set(("spots[" + std::to_string(i++) + "]").c_str(), Vector3{s.arc, s.z, s.radius * s.shade});
    }
}

Habitat::~Habitat() {
    UnloadMesh(shell_);
    UnloadMesh(person_);
}

void Habitat::draw(Vector3 eye, double angle, float time) const {
    paint_.set("eye", turn(eye, -angle));
    paint_.set("time", time);
    paint_.set("standing", 0);
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    paint_.draw(shell_, MatrixRotateZ(static_cast<float>(angle)));
    rlEnableBackfaceCulling();
}

void Habitat::drawPerson(Vector3 place, float heading, double angle) const {
    const Site s(place.x, place.z, -heading);
    const Vector3 x = turn(s.axes[0], angle), y = turn(s.axes[1], angle), z = turn(s.axes[2], angle), at = turn(s.origin, angle);
    const Matrix shape{x.x, y.x, z.x, at.x, x.y, y.y, z.y, at.y, x.z, y.z, z.z, at.z, 0.0f, 0.0f, 0.0f, 1.0f};
    paint_.set("standing", 1);
    rlDisableBackfaceCulling();
    paint_.draw(person_, shape);
    rlEnableBackfaceCulling();
}

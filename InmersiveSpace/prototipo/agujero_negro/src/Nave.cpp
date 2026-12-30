#include "Nave.h"

#include <algorithm>
#include <cmath>

#include "raymath.h"
#include "rlgl.h"

namespace {

constexpr Color kCasco{196, 202, 214, 255};
constexpr Color kAla{92, 112, 150, 255};
constexpr Color kPunta{214, 104, 52, 255};
constexpr Color kCabina{70, 170, 220, 255};
constexpr Color kMotor{255, 190, 110, 255};
constexpr Color kMotorAzul{190, 225, 255, 255};

}  // namespace

void Nave::cuadro(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color color) {
    triangulos_.push_back({a, b, c, color});
    triangulos_.push_back({a, c, d, color});
}

Nave::~Nave() {
    UnloadTexture(halo_);
}

Nave::Nave() {
    Image mancha = GenImageColor(128, 128, BLANK);
    for (int y = 0; y < 128; ++y) {
        for (int x = 0; x < 128; ++x) {
            const float d = std::hypot(static_cast<float>(x) - 63.5f, static_cast<float>(y) - 63.5f) / 63.5f;
            const float suave = std::pow(std::max(1.0f - d, 0.0f), 2.4f);
            ImageDrawPixel(&mancha, x, y, {255, 255, 255, static_cast<unsigned char>(255.0f * suave)});
        }
    }
    halo_ = LoadTextureFromImage(mancha);
    SetTextureFilter(halo_, TEXTURE_FILTER_BILINEAR);
    UnloadImage(mancha);

    // Fuselaje: anillos de seis lados.
    struct Anillo {
        float z, radio;
    };
    constexpr Anillo kAnillos[] = {{-1.1f, 0.01f}, {-0.5f, 0.15f}, {0.3f, 0.21f}, {0.8f, 0.15f}};
    constexpr int kLados = 6;
    const auto vertice = [](const Anillo& anillo, int lado) {
        const float angulo = (static_cast<float>(lado) + 0.5f) * 2.0f * PI / kLados;
        return Vector3{std::cos(angulo) * anillo.radio, std::sin(angulo) * anillo.radio * 0.75f, anillo.z};
    };
    for (int i = 0; i + 1 < 4; ++i) {
        for (int k = 0; k < kLados; ++k) {
            cuadro(vertice(kAnillos[i], k), vertice(kAnillos[i + 1], k), vertice(kAnillos[i + 1], k + 1),
                   vertice(kAnillos[i], k + 1), kCasco);
        }
    }
    for (int k = 0; k < kLados; ++k) {
        triangulos_.push_back({vertice(kAnillos[3], k), {0.0f, 0.0f, 0.8f}, vertice(kAnillos[3], k + 1), kMotor});
    }
    triangulos_.push_back({{0.0f, 0.13f, -0.55f}, {-0.09f, 0.14f, -0.1f}, {0.0f, 0.25f, -0.1f}, kCabina});
    triangulos_.push_back({{0.0f, 0.13f, -0.55f}, {0.0f, 0.25f, -0.1f}, {0.09f, 0.14f, -0.1f}, kCabina});
    triangulos_.push_back({{-0.09f, 0.14f, -0.1f}, {0.0f, 0.16f, 0.25f}, {0.0f, 0.25f, -0.1f}, kCabina});
    triangulos_.push_back({{0.0f, 0.25f, -0.1f}, {0.0f, 0.16f, 0.25f}, {0.09f, 0.14f, -0.1f}, kCabina});
    for (const float x : {-1.0f, 1.0f}) {
        cuadro({x * 0.15f, 0.0f, -0.25f}, {x * 0.15f, 0.0f, 0.6f}, {x * 0.85f, -0.05f, 0.75f}, {x * 0.85f, -0.05f, 0.4f}, kAla);
        cuadro({x * 0.85f, -0.05f, 0.4f}, {x * 0.85f, -0.05f, 0.75f}, {x * 1.05f, 0.12f, 0.85f}, {x * 1.05f, 0.12f, 0.6f}, kPunta);
        triangulos_.push_back({{x * 0.12f, 0.1f, 0.3f}, {x * 0.12f, 0.1f, 0.75f}, {x * 0.24f, 0.42f, 0.85f}, kPunta});
    }
}

void Nave::dibujar(Vector3 posicion, Vector3 derecha, Vector3 arriba, Vector3 atras, float estiramiento,
                   Vector3 luz, bool azul) const {
    const float lados = 1.0f / std::sqrt(estiramiento);  // conserva el volumen
    const auto colocar = [&](Vector3 v) { 
        return posicion + derecha * (v.x * lados) + arriba * (v.y * lados) + atras * (v.z * estiramiento);
    };
    rlDisableBackfaceCulling();
    rlBegin(RL_TRIANGLES);
    for (const Triangulo& t : triangulos_) {
        const Vector3 a = colocar(t.a), b = colocar(t.b), c = colocar(t.c);
        Vector3 normal = Vector3Normalize(Vector3CrossProduct(b - a, c - a));
        if (Vector3DotProduct(normal, a) > 0.0f) normal = Vector3Negate(normal);  // la cara que ve la cámara
        const float lado = Vector3DotProduct(normal, luz);  // por detrás llega menos luz, reflejada
        const bool brilla = t.color.r == kMotor.r && t.color.g == kMotor.g;
        const float brillo = brilla ? 1.0f : 0.3f + (lado > 0.0f ? 0.7f : -0.35f) * lado;
        const auto canal = [&](unsigned char valor) { return static_cast<unsigned char>(static_cast<float>(valor) * brillo); };
        const Color tono = brilla && azul ? kMotorAzul : t.color;
        rlColor4ub(canal(tono.r), canal(tono.g), canal(tono.b), 255);
        rlVertex3f(a.x, a.y, a.z);
        rlVertex3f(b.x, b.y, b.z);
        rlVertex3f(c.x, c.y, c.z);
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}

void Nave::dibujarPropulsor(Vector3 posicion, Vector3 derecha, Vector3 arriba, Vector3 atras, float fuerza,
                            float tiempo) const {
    const float pulso = 1.0f + 0.06f * std::sin(tiempo * 47.0f) + 0.04f * std::sin(tiempo * 83.0f);
    const Vector3 boca = posicion + atras * 0.8f;
    rlDrawRenderBatchActive();
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();

    // Conos uno dentro de otro, que se apagan hacia la punta.
    struct Cono {
        float radio, largo;
        Color color;
    };
    constexpr Cono kConos[] = {{0.17f, 1.0f, {40, 90, 255, 90}}, {0.12f, 0.75f, {70, 150, 255, 120}}, {0.07f, 0.5f, {200, 230, 255, 170}}};
    constexpr int kLados = 14;
    rlBegin(RL_TRIANGLES);
    for (const Cono& cono : kConos) {
        const Vector3 punta = boca + atras * (cono.largo * (0.35f + 1.35f * fuerza) * pulso);
        for (int i = 0; i < kLados; ++i) {
            const auto borde = [&](int lado) {
                const float angulo = static_cast<float>(lado) * 2.0f * PI / kLados;
                return boca + (derecha * std::cos(angulo) + arriba * (std::sin(angulo) * 0.8f)) * cono.radio;
            };
            const Vector3 a = borde(i), b = borde(i + 1);
            rlColor4ub(cono.color.r, cono.color.g, cono.color.b, cono.color.a);
            rlVertex3f(a.x, a.y, a.z);
            rlVertex3f(b.x, b.y, b.z);
            rlColor4ub(cono.color.r, cono.color.g, cono.color.b, 0);
            rlVertex3f(punta.x, punta.y, punta.z);
        }
    }
    rlEnd();

    // Halo que mira a la cámara, que está en el origen.
    const Vector3 frente = Vector3Normalize(boca);
    const Vector3 lado = Vector3Normalize(Vector3CrossProduct(frente, arriba));
    const Vector3 alto = Vector3CrossProduct(lado, frente);
    rlSetTexture(halo_.id);
    rlBegin(RL_QUADS);
    const auto mancha = [&](float radio, Color color) {
        const Vector3 x = lado * radio, y = alto * radio, centro = boca - frente * 0.05f;
        const Vector3 esquinas[] = {centro - x - y, centro + x - y, centro + x + y, centro - x + y};
        constexpr Vector2 kUv[] = {{0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}};
        rlColor4ub(color.r, color.g, color.b, color.a);
        for (int i = 0; i < 4; ++i) {
            rlTexCoord2f(kUv[i].x, kUv[i].y);
            rlVertex3f(esquinas[i].x, esquinas[i].y, esquinas[i].z);
        }
    };
    const auto opaco = [&](float valor) { return static_cast<unsigned char>(std::clamp(valor * pulso, 0.0f, 1.0f) * 255.0f); };
    mancha(0.75f + 0.65f * fuerza, {45, 105, 255, opaco(0.45f + 0.4f * fuerza)});
    mancha(0.30f + 0.12f * fuerza, {170, 215, 255, opaco(0.7f + 0.3f * fuerza)});
    rlEnd();
    rlSetTexture(0);
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
    EndBlendMode();
}

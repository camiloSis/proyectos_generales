#include "world/SkyPhotos.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "core/AssetManager.h"
#include "raymath.h"
#include "rlgl.h"

namespace {
constexpr float kDistance = 100.0f;  // cualquiera: no escribe profundidad y sigue a la cámara
}

SkyPhotos::SkyPhotos() : shader_(assets::loadShader("", "skyphoto")) {}

SkyPhotos::~SkyPhotos() {
    clear();
    UnloadShader(shader_);
}

void SkyPhotos::clear() {
    for (const Photo& photo : photos_) UnloadTexture(photo.texture);
    photos_.clear();
}

void SkyPhotos::load(const std::vector<PhotoSpec>& photos) {
    clear();
    if (shader_.id == rlGetShaderIdDefault()) return;  // se vería el recorte
    for (const PhotoSpec& spec : photos) {
        const std::string file = assets::path("textures/fotos/" + spec.image);
        if (!FileExists(file.c_str())) {
            TraceLog(LOG_WARNING, "RECURSOS: falta la foto '%s', se omite", file.c_str());
            continue;
        }
        Texture2D texture = LoadTexture(file.c_str());
        if (texture.id == 0) continue;
        GenTextureMipmaps(&texture);
        SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
        SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);

        const Matrix turn = MatrixMultiply(MatrixRotateZ(spec.roll * DEG2RAD),
                                           MatrixMultiply(MatrixRotateX(spec.elevation * DEG2RAD), MatrixRotateY(-spec.azimuth * DEG2RAD)));
        const float half = kDistance * std::tan(spec.size * 0.5f * DEG2RAD);
        const float longest = static_cast<float>(std::max(texture.width, texture.height));
        const float width = half * static_cast<float>(texture.width) / longest;
        const float height = half * static_cast<float>(texture.height) / longest;
        photos_.push_back({texture, Vector3Transform({0.0f, 0.0f, -kDistance}, turn), Vector3Transform({width, 0.0f, 0.0f}, turn),
                           Vector3Transform({0.0f, height, 0.0f}, turn), spec.brightness});
    }
}

void SkyPhotos::draw(const Camera3D& camera, float brightness) const {
    if (photos_.empty()) return;
    BeginBlendMode(BLEND_ADDITIVE);
    BeginShaderMode(shader_);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    for (const Photo& photo : photos_) {
        const auto shade = static_cast<unsigned char>(Clamp(photo.brightness * brightness, 0.0f, 1.0f) * 255.0f);
        const Vector3 center = camera.position + photo.center;
        const auto corner = [&](float u, float v) {
            const Vector3 p = center + photo.right * (2.0f * u - 1.0f) + photo.up * (1.0f - 2.0f * v);
            rlTexCoord2f(u, v);
            rlVertex3f(p.x, p.y, p.z);
        };
        rlSetTexture(photo.texture.id);
        rlBegin(RL_QUADS);
        rlColor4ub(shade, shade, shade, 255);
        corner(0.0f, 1.0f);
        corner(1.0f, 1.0f);
        corner(1.0f, 0.0f);
        corner(0.0f, 0.0f);
        rlEnd();
    }
    rlSetTexture(0);
    EndShaderMode();  // envía lo pendiente antes de restaurar el estado
    EndBlendMode();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

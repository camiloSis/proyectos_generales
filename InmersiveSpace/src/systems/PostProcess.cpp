#include "systems/PostProcess.h"

#include <algorithm>
#include <string>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "raymath.h"
#include "rlgl.h"

namespace {

// Color en coma flotante: guarda brillos mayores que el blanco de la pantalla.
RenderTexture2D loadTarget(int width, int height, bool depth) {
    RenderTexture2D target{};
    target.id = rlLoadFramebuffer();
    target.texture = {rlLoadTexture(nullptr, width, height, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16, 1), width, height, 1,
                      PIXELFORMAT_UNCOMPRESSED_R16G16B16A16};
    rlFramebufferAttach(target.id, target.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    if (depth) {
        target.depth.id = rlLoadTextureDepth(width, height, true);
        target.depth.width = width;
        target.depth.height = height;
        rlFramebufferAttach(target.id, target.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
    }
    if (!rlFramebufferComplete(target.id)) TraceLog(LOG_WARNING, "EFECTOS: destino de render incompleto");
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(target.texture, TEXTURE_WRAP_CLAMP);
    return target;
}

bool loadPass(Shader& shader, const char* name) {
    const std::string file = assets::path(std::string("shaders/") + name + ".fs");
    if (!FileExists(file.c_str())) {
        TraceLog(LOG_WARNING, "RECURSOS: falta '%s', se desactivan los efectos", file.c_str());
        return false;
    }
    shader = LoadShader(nullptr, file.c_str());
    return IsShaderValid(shader) && shader.id != rlGetShaderIdDefault();
}

void setVector(Shader shader, const char* name, Vector2 value) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_VEC2);
}

// Pinta una textura completa ocupando width x height. La altura negativa
// compensa que OpenGL guarda las filas al revés.
void drawFull(Texture2D texture, int width, int height) {
    DrawTexturePro(texture, {0.0f, 0.0f, static_cast<float>(texture.width), -static_cast<float>(texture.height)},
                   {0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)}, {0.0f, 0.0f}, 0.0f, WHITE);
}

Vector2 texelOf(Texture2D texture) {
    return {1.0f / static_cast<float>(texture.width), 1.0f / static_cast<float>(texture.height)};
}

}  // namespace

PostProcess::PostProcess() {
    // Sin cortocircuito: así se avisa de todos los que faltan.
    const bool loaded[] = {loadPass(bright_, "bloom_bright"), loadPass(blur_, "bloom_blur"),
                           loadPass(composite_, "composite"), loadPass(fxaa_, "fxaa")};
    ready_ = std::all_of(std::begin(loaded), std::end(loaded), [](bool ok) { return ok; });
    if (!ready_) return;
    SetShaderValue(composite_, GetShaderLocation(composite_, "bloomStrength"), &config::kBloomStrength,
                   SHADER_UNIFORM_FLOAT);
    resize();
}

PostProcess::~PostProcess() {
    release();
    for (const Shader& shader : {bright_, blur_, composite_, fxaa_}) {
        if (shader.id != 0) UnloadShader(shader);
    }
}

void PostProcess::release() {
    if (width_ == 0) return;
    for (const Targets& t : targets_) {
        for (const RenderTexture2D& target : {t.scene, t.near[0], t.near[1], t.far[0], t.far[1], t.final}) {
            UnloadRenderTexture(target);
        }
    }
}

void PostProcess::resize() {
    release();
    width_ = GetScreenWidth();
    height_ = GetScreenHeight();
    const float fit = std::min(1.0f, static_cast<float>(config::kMaxRenderHeight) / static_cast<float>(std::max(height_, 1)));
    for (std::size_t level = 0; level < std::size(targets_); ++level) {
        const float scale = fit * config::kRenderScales[level];
        const int width = std::max(static_cast<int>(static_cast<float>(width_) * scale), 16);
        const int height = std::max(static_cast<int>(static_cast<float>(height_) * scale), 16);
        Targets& t = targets_[level];
        t.scene = loadTarget(width, height, true);
        t.final = loadTarget(width, height, false);
        for (int i = 0; i < 2; ++i) {
            t.near[i] = loadTarget(width / 4, height / 4, false);
            t.far[i] = loadTarget(width / 16, height / 16, false);
        }
    }
}

void PostProcess::begin(Color background) {
    if (ready_) {
        if (GetScreenWidth() != width_ || GetScreenHeight() != height_) resize();
        BeginTextureMode(targets_[level_].scene);
    }
    ClearBackground(background);
}

void PostProcess::end() {
    if (!ready_) return;
    EndTextureMode();
    Targets& t = targets_[level_];

    const auto pass = [](const RenderTexture2D& target, Shader shader, Texture2D source) {
        BeginTextureMode(target);
        BeginShaderMode(shader);
        drawFull(source, target.texture.width, target.texture.height);
        EndShaderMode();
        EndTextureMode();
    };
    const auto blur = [&](RenderTexture2D* pair) {
        const Vector2 texel = texelOf(pair[0].texture);
        setVector(blur_, "texel", {texel.x, 0.0f});
        pass(pair[1], blur_, pair[0].texture);
        setVector(blur_, "texel", {0.0f, texel.y});
        pass(pair[0], blur_, pair[1].texture);
    };
    setVector(bright_, "texel", texelOf(t.scene.texture));
    pass(t.near[0], bright_, t.scene.texture);
    blur(t.near);
    setVector(blur_, "texel", {texelOf(t.near[0].texture).x * 2.0f, 0.0f});
    pass(t.far[0], blur_, t.near[0].texture);
    blur(t.far);
    blur(t.far);

    BeginTextureMode(t.final);
    BeginShaderMode(composite_);
    SetShaderValueTexture(composite_, GetShaderLocation(composite_, "bloomNear"), t.near[0].texture);
    SetShaderValueTexture(composite_, GetShaderLocation(composite_, "bloomFar"), t.far[0].texture);
    drawFull(t.scene.texture, t.final.texture.width, t.final.texture.height);
    EndShaderMode();
    EndTextureMode();

    setVector(fxaa_, "texel", texelOf(t.final.texture));
    BeginShaderMode(fxaa_);
    drawFull(t.final.texture, width_, height_);
    EndShaderMode();
}

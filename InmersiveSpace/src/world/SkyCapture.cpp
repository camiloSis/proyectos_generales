#include "world/SkyCapture.h"

#include "raymath.h"
#include "rlgl.h"

namespace {
constexpr int kFaceSize = 1024;
}

SkyCapture::SkyCapture() {
    cube_ = {rlLoadTextureCubemap(nullptr, kFaceSize, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 1), kFaceSize, kFaceSize, 1,
             PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    target_.id = rlLoadFramebuffer();
    target_.texture = cube_;
    target_.depth.id = rlLoadTextureDepth(kFaceSize, kFaceSize, true);
    target_.depth.width = kFaceSize;
    target_.depth.height = kFaceSize;
    rlFramebufferAttach(target_.id, target_.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
}

SkyCapture::~SkyCapture() {
    rlUnloadTexture(cube_.id);
    rlUnloadFramebuffer(target_.id);  // también libera la profundidad
}

void SkyCapture::capture(Vector3 eye, Quaternion rotation, const std::function<void(const Camera3D&)>& draw) {
    // Orden y orientación que espera OpenGL.
    constexpr Vector3 kForward[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    constexpr Vector3 kUp[] = {{0, -1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {0, -1, 0}, {0, -1, 0}};
    for (int face = 0; face < 6; ++face) {
        rlFramebufferAttach(target_.id, cube_.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_CUBEMAP_POSITIVE_X + face, 0);
        Camera3D camera{};
        camera.position = eye;
        camera.target = eye + Vector3RotateByQuaternion(kForward[face], rotation);
        camera.up = Vector3RotateByQuaternion(kUp[face], rotation);
        camera.fovy = 90.0f;
        camera.projection = CAMERA_PERSPECTIVE;
        BeginTextureMode(target_);
        ClearBackground(BLACK);
        BeginMode3D(camera);
        draw(camera);
        EndMode3D();
        EndTextureMode();
    }
}

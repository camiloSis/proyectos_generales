#include "core/Input.h"

#include "core/Config.h"

namespace {
constexpr int kSkipFrames = 3;
constexpr float kTapTime = 0.25f;  // segundos; más es mantener la tecla
}

void Input::captureMouse() {
    DisableCursor();
    framesToSkip_ = kSkipFrames;
}

void Input::releaseMouse() {
    EnableCursor();
}

InputState Input::poll() {
    InputState state;
    if (!IsWindowFocused()) {
        framesToSkip_ = kSkipFrames;
        rightHeld_ = -1.0f;
        return state;
    }

    if (framesToSkip_ > 0) {
        --framesToSkip_;
    } else {
        const Vector2 delta = GetMouseDelta();
        state.yaw = -delta.x * config::kMouseSensitivity;
        state.pitch = -delta.y * config::kMouseSensitivity * (config::kInvertY ? -1.0f : 1.0f);
    }

    if (IsKeyDown(KEY_D)) state.strafe += 1.0f;
    if (IsKeyDown(KEY_A)) state.strafe -= 1.0f;
    if (IsKeyDown(KEY_W)) state.throttle += 1.0f;
    if (IsKeyDown(KEY_S)) state.throttle -= 1.0f;
    if (IsKeyDown(KEY_RIGHT)) state.adjust += 1.0f;
    if (IsKeyDown(KEY_LEFT)) state.adjust -= 1.0f;
    if (IsKeyDown(KEY_UP)) state.resize += 1.0f;
    if (IsKeyDown(KEY_DOWN)) state.resize -= 1.0f;
    state.turbo = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    state.freeFall = IsKeyPressed(KEY_F);
    state.action = IsKeyPressed(KEY_E);
    state.mode = IsKeyPressed(KEY_R);
    state.probe = IsKeyPressed(KEY_G);
    state.flow = IsKeyPressed(KEY_C);
    state.map = IsKeyPressed(KEY_P);
    if (IsKeyPressed(KEY_D)) {
        rightHeld_ = 0.0f;
    } else if (rightHeld_ >= 0.0f) {
        rightHeld_ += GetFrameTime();
        if (!IsKeyDown(KEY_D)) {
            state.tapRight = rightHeld_ < kTapTime;
            rightHeld_ = -1.0f;
        }
    }
    state.fire = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    return state;
}

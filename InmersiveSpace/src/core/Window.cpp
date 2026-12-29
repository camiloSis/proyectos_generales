#include "core/Window.h"

#include <stdexcept>

#include "core/Config.h"
#include "raylib.h"
#include "rlgl.h"

Window::Window() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(config::kWindowWidth, config::kWindowHeight, config::kWindowTitle);
    if (!IsWindowReady()) throw std::runtime_error("No se pudo crear la ventana");
    SetWindowMinSize(config::kMinWindowWidth, config::kMinWindowHeight);
    SetTargetFPS(config::kTargetFps);
    SetExitKey(KEY_NULL);  // Esc es pausa
    rlSetClipPlanes(config::kNearPlane, config::kFarPlane);
}

Window::~Window() {
    CloseWindow();
}

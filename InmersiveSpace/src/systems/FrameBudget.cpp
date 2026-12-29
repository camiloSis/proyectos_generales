#include "systems/FrameBudget.h"

#include <algorithm>

namespace {

constexpr float kWindow = 1.0f;
constexpr int kSlowFrames = 5;         // un pico suelto no cuenta
constexpr float kLate = 1.3f;          // veces la duración prevista
constexpr float kMinPatience = 15.0f;
constexpr float kMaxPatience = 60.0f;
constexpr float kRegret = 4.0f;        // si vuelve a fallar tan pronto, subir fue un error

}  // namespace

int FrameBudget::update(float frameTime, float target) {
    window_ += frameTime;
    smooth_ += frameTime;
    sinceRaise_ += frameTime;
    if (frameTime > target * kLate) ++slow_;

    if (slow_ >= kSlowFrames) {
        if (level_ + 1 < levels_) {
            ++level_;
            // Espera más cada vez para no estar cambiando de nivel sin parar.
            patience_ = sinceRaise_ < kRegret ? std::min(patience_ * 2.0f, kMaxPatience) : kMinPatience;
        }
        slow_ = 0;
        window_ = 0.0f;
        smooth_ = 0.0f;
    } else if (window_ >= kWindow) {
        slow_ = 0;
        window_ = 0.0f;
    }
    if (level_ > 0 && smooth_ >= patience_) {
        --level_;
        smooth_ = 0.0f;
        sinceRaise_ = 0.0f;
    }
    return level_;
}

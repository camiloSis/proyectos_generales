#pragma once

#include <array>

#include "raylib.h"
#include "systems/SoundCue.h"

// Música, motor y efectos. Sin tarjeta de sonido o sin archivos, el juego sigue en silencio.
class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    void play(SoundEvent event);
    // speed: 0 a 1 respecto al turbo. running: falso en pausa y menús.
    void update(float speed, bool running, float dt);
    void toggleMute();
    bool muted() const { return muted_; }

private:
    static constexpr std::size_t kVoices = 5;  // copias simultáneas de cada efecto
    struct Effect {
        std::array<Sound, kVoices> voices{};
        std::size_t next = 0;
        bool loaded = false;
    };

    std::array<Effect, static_cast<std::size_t>(SoundCue::Count)> effects_{};
    Music engine_{};
    Music music_{};
    bool engineLoaded_ = false;
    bool musicLoaded_ = false;
    bool muted_ = false;
    float enginePitch_ = 0.6f;
    float engineVolume_ = 0.0f;
};

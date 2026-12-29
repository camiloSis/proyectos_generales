#pragma once

// Sonidos puntuales que la partida pide reproducir.
enum class SoundCue { Shot, Explosion, Crash, Travel, Portal, Click, Count };

struct SoundEvent {
    SoundCue cue;
    float volume;  // 0 a 1, ya atenuado por la distancia
};

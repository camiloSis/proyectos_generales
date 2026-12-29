#include "systems/Audio.h"

#include <cmath>
#include <string>

#include "core/AssetManager.h"
#include "core/Config.h"

namespace {

constexpr const char* kFiles[] = {"disparo", "explosion", "choque", "viaje", "portal", "clic"};
static_assert(sizeof(kFiles) / sizeof(kFiles[0]) == static_cast<std::size_t>(SoundCue::Count));

bool openStream(Music& music, const char* name) {
    const std::string file = assets::path(name);
    if (!FileExists(file.c_str())) {
        TraceLog(LOG_WARNING, "RECURSOS: falta '%s'", file.c_str());
        return false;
    }
    music = LoadMusicStream(file.c_str());
    if (!IsMusicValid(music)) return false;
    music.looping = true;
    SetMusicVolume(music, 0.0f);
    PlayMusicStream(music);
    return true;
}

}  // namespace

Audio::Audio() {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    SetMasterVolume(config::kMasterVolume);
    for (std::size_t i = 0; i < effects_.size(); ++i) {
        const std::string file = assets::path(std::string("sounds/") + kFiles[i] + ".wav");
        if (!FileExists(file.c_str())) {
            TraceLog(LOG_WARNING, "RECURSOS: falta '%s'", file.c_str());
            continue;
        }
        Effect& effect = effects_[i];
        effect.voices[0] = LoadSound(file.c_str());
        effect.loaded = IsSoundValid(effect.voices[0]);
        for (std::size_t v = 1; effect.loaded && v < kVoices; ++v) effect.voices[v] = LoadSoundAlias(effect.voices[0]);
    }
    engineLoaded_ = openStream(engine_, "sounds/motor.wav");
    musicLoaded_ = openStream(music_, "music/ambiente.ogg");
}

Audio::~Audio() {
    if (engineLoaded_) UnloadMusicStream(engine_);
    if (musicLoaded_) UnloadMusicStream(music_);
    for (Effect& effect : effects_) {
        if (!effect.loaded) continue;
        for (std::size_t v = 1; v < kVoices; ++v) UnloadSoundAlias(effect.voices[v]);
        UnloadSound(effect.voices[0]);
    }
    if (IsAudioDeviceReady()) CloseAudioDevice();
}

void Audio::play(SoundEvent event) {
    Effect& effect = effects_[static_cast<std::size_t>(event.cue)];
    if (!effect.loaded || event.volume < 0.01f) return;
    const Sound& voice = effect.voices[effect.next];
    // Pequeña variación de tono: los disparos seguidos no suenan idénticos.
    const float step = static_cast<float>(effect.next) / static_cast<float>(kVoices - 1);
    SetSoundPitch(voice, event.cue == SoundCue::Travel ? 1.0f : 0.95f + 0.1f * step);
    SetSoundVolume(voice, event.volume);
    PlaySound(voice);
    effect.next = (effect.next + 1) % kVoices;
}

void Audio::update(float speed, bool running, float dt) {
    const float blend = 1.0f - std::exp(-6.0f * dt);
    enginePitch_ += (0.6f + 1.1f * speed - enginePitch_) * blend;
    engineVolume_ += ((running ? 0.12f + 0.38f * speed : 0.0f) - engineVolume_) * blend;
    if (engineLoaded_) {
        SetMusicPitch(engine_, enginePitch_);
        SetMusicVolume(engine_, engineVolume_);
        UpdateMusicStream(engine_);
    }
    if (musicLoaded_) {
        SetMusicVolume(music_, config::kMusicVolume);
        UpdateMusicStream(music_);
    }
}

void Audio::toggleMute() {
    muted_ = !muted_;
    SetMasterVolume(muted_ ? 0.0f : config::kMasterVolume);
}

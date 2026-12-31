#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/Input.h"
#include "entities/Ship.h"
#include "raylib.h"
#include "systems/SoundCue.h"
#include "world/Destination.h"

class BodyPainter;
class Fonts;
class ShipModel;

// Lo que ya está cargado y los escenarios comparten en vez de duplicar.
struct ScenarioResources {
    BodyPainter& painter;
    const ShipModel& shipModel;
};

// Nombre que se muestra sobre algo del lugar.
struct ScenarioLabel {
    const char* text;
    Vector3 position;
    float radius;
};

// Dato para el panel de la esquina inferior derecha.
struct ScenarioReadout {
    const char* label;
    std::string value;
};

// Lugar con sus propias reglas y dibujo, aparte de los destinos astronómicos que
// describe Scene. Carga sus recursos al construirse y los libera al destruirse:
// solo existe mientras se visita.
class Scenario {
public:
    Scenario() = default;
    virtual ~Scenario() = default;
    Scenario(const Scenario&) = delete;
    Scenario& operator=(const Scenario&) = delete;

    virtual void update(const InputState& input, float dt) = 0;
    // Un cuadro del salto: warp va de 0 (normal) a 1 (máxima velocidad).
    virtual void travel(float warp, float dt) = 0;
    virtual void draw() = 0;

    // Para los instrumentos.
    virtual const Ship& ship() const = 0;
    virtual const Camera3D& camera() const = 0;
    virtual bool piloting() const { return true; }  // si no, sin panel de vuelo
    virtual std::optional<Vector3> aim() const;     // punto que marca la mira
    virtual float hull() const { return 100.0f; }  // de 0 a config::kMaxHull
    virtual std::string status() const { return {}; }   // línea bajo el nombre del lugar
    virtual std::string message() const { return {}; }  // aviso destacado
    virtual std::vector<ScenarioLabel> labels() const { return {}; }
    virtual std::vector<ScenarioReadout> readouts() const { return {}; }
    // Instrumentos propios del lugar, sobre el panel de datos.
    virtual void drawInstruments(const Fonts&) const {}
    virtual const char* help() const = 0;
    // Segundos que pasan en la Tierra por cada uno a bordo.
    virtual double earthPace() const { return 1.0; }

    // Sonidos pedidos desde la última llamada a clearSounds.
    const std::vector<SoundEvent>& sounds() const { return sounds_; }
    void clearSounds() { sounds_.clear(); }

protected:
    void play(SoundCue cue, float volume) { sounds_.push_back({cue, volume}); }

private:
    std::vector<SoundEvent> sounds_;
};

// Crea el escenario que pide el destino; nulo si no es de este tipo.
std::unique_ptr<Scenario> makeScenario(const SceneSpec& spec, const ScenarioResources& resources);

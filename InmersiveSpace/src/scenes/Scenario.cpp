#include "scenes/Scenario.h"

#include "core/Config.h"
#include "raymath.h"
#include "scenes/Gargantua.h"
#include "scenes/IcePlanet.h"
#include "scenes/Lookout.h"
#include "scenes/SaturnWormhole.h"
#include "scenes/SpinStation.h"
#include "scenes/Tesseract.h"
#include "scenes/WaterPlanet.h"
#include "scenes/WhiteHole.h"

std::optional<Vector3> Scenario::aim() const {
    return ship().position() + ship().forward() * config::kAimDistance;
}

std::unique_ptr<Scenario> makeScenario(const SceneSpec& spec, const ScenarioResources& resources) {
    switch (spec.type) {
        case SceneType::Lookout: return std::make_unique<Lookout>(resources, spec);
        case SceneType::SaturnWormhole: return std::make_unique<SaturnWormhole>(resources, spec);
        case SceneType::Gargantua: return std::make_unique<Gargantua>(resources, spec);
        case SceneType::WaterPlanet: return std::make_unique<WaterPlanet>(resources);
        case SceneType::IcePlanet: return std::make_unique<IcePlanet>(resources);
        case SceneType::Tesseract: return std::make_unique<Tesseract>(resources);
        case SceneType::SpinStation: return std::make_unique<SpinStation>(spec);
        case SceneType::WhiteHole: return std::make_unique<WhiteHole>(resources, spec);
        default: return nullptr;
    }
}

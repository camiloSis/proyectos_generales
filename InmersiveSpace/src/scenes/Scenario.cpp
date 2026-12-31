#include "scenes/Scenario.h"

#include "scenes/Gargantua.h"
#include "scenes/IcePlanet.h"
#include "scenes/Lookout.h"
#include "scenes/SaturnWormhole.h"
#include "scenes/Tesseract.h"
#include "scenes/WaterPlanet.h"

std::unique_ptr<Scenario> makeScenario(const SceneSpec& spec, const ScenarioResources& resources) {
    switch (spec.type) {
        case SceneType::Lookout: return std::make_unique<Lookout>(resources, spec);
        case SceneType::SaturnWormhole: return std::make_unique<SaturnWormhole>(resources, spec);
        case SceneType::Gargantua: return std::make_unique<Gargantua>(resources, spec);
        case SceneType::WaterPlanet: return std::make_unique<WaterPlanet>(resources);
        case SceneType::IcePlanet: return std::make_unique<IcePlanet>(resources);
        case SceneType::Tesseract: return std::make_unique<Tesseract>(resources);
        default: return nullptr;
    }
}

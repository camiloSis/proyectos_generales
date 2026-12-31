cmake_minimum_required(VERSION 3.25)
project(juego_naves LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de compilacion" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
# SYSTEM: los avisos de las cabeceras de raylib no se mezclan con los nuestros.
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 6.2
    GIT_SHALLOW TRUE
    SYSTEM)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
    SYSTEM)
FetchContent_MakeAvailable(raylib json)
# Los panoramas de assets/textures son JPG, que raylib trae desactivado.
target_compile_definitions(raylib PRIVATE SUPPORT_FILEFORMAT_JPG=1)

find_package(Threads REQUIRED)

add_executable(juego_naves
    src/main.cpp
    src/core/Game.cpp
    src/core/ShaderMaterial.cpp
    src/core/Simulation.cpp
    src/core/Window.cpp
    src/core/Input.cpp
    src/core/ChaseCamera.cpp
    src/entities/Asteroid.cpp
    src/entities/Projectile.cpp
    src/entities/Ship.cpp
    src/entities/ShipModel.cpp
    src/scenes/FlightScenario.cpp
    src/scenes/Gargantua.cpp
    src/scenes/IcePlanet.cpp
    src/scenes/Lookout.cpp
    src/scenes/SaturnWormhole.cpp
    src/scenes/Scenario.cpp
    src/scenes/SpinStation.cpp
    src/scenes/Tesseract.cpp
    src/scenes/WaterPlanet.cpp
    src/scenes/WhiteHole.cpp
    src/systems/Audio.cpp
    src/systems/Collision.cpp
    src/systems/Debris.cpp
    src/systems/FrameBudget.cpp
    src/systems/FallingProbe.cpp
    src/systems/Gravity.cpp
    src/systems/PhysicalFall.cpp
    src/systems/SpinBall.cpp
    src/systems/HoleFlight.cpp
    src/systems/MissionClock.cpp
    src/systems/Particles.cpp
    src/systems/PostProcess.cpp
    src/systems/Tide.cpp
    src/core/AssetManager.cpp
    src/ui/DestinationMenu.cpp
    src/ui/ErgosphereMap.cpp
    src/ui/Fonts.cpp
    src/ui/Hud.cpp
    src/ui/PenroseMap.cpp
    src/world/Beacon.cpp
    src/world/BodyPainter.cpp
    src/world/Destination.cpp
    src/world/FrozenClouds.cpp
    src/world/Frustum.cpp
    src/world/GravityLens.cpp
    src/world/Kerr.cpp
    src/world/Habitat.cpp
    src/world/MeshBuilder.cpp
    src/world/Noise.cpp
    src/world/Ocean.cpp
    src/world/Scene.cpp
    src/world/SkyCapture.cpp
    src/world/SkyPair.cpp
    src/world/SkyPhotos.cpp
    src/world/RingShip.cpp
    src/world/Skybox.cpp
    src/world/Snowfall.cpp
    src/world/Ergosphere.cpp
    src/world/Outflow.cpp
    src/world/RingGate.cpp
    src/world/SpaceFlow.cpp
    src/world/Planet.cpp
    src/world/Galaxy.cpp
    src/world/SoftDot.cpp
    src/world/SpriteCloud.cpp
    src/world/StarField.cpp
    src/world/Terrain.cpp
    src/world/TimeGrid.cpp
    src/world/TimeRoom.cpp
    src/world/Universe.cpp)
target_include_directories(juego_naves PRIVATE src)
target_compile_options(juego_naves PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
target_link_libraries(juego_naves PRIVATE raylib nlohmann_json::nlohmann_json Threads::Threads)

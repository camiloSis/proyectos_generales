#pragma once

#include "raylib.h"

// Valores ajustables del juego. Distancias en unidades, tiempos en segundos.
namespace config {

// Ventana
inline constexpr int kWindowWidth = 1280;
inline constexpr int kWindowHeight = 720;
inline constexpr int kMinWindowWidth = 1000;
inline constexpr int kMinWindowHeight = 600;
inline constexpr const char* kWindowTitle = "Exploración del universo";
inline constexpr int kTargetFps = 60;
inline constexpr float kMaxFrameTime = 0.05f;  // evita saltos si un cuadro se demora
inline constexpr Color kBackground{5, 5, 15, 255};

// Mouse
inline constexpr float kMouseSensitivity = 0.0022f;  // radianes por píxel
inline constexpr bool kInvertY = false;
inline constexpr float kMaxPitchDegrees = 89.0f;

// Nave
inline constexpr float kCruiseSpeed = 60.0f;
inline constexpr float kTurboSpeed = 200.0f;
inline constexpr float kAcceleration = 35.0f;
inline constexpr float kBraking = 55.0f;
inline constexpr float kTurboAcceleration = 150.0f;
inline constexpr float kStrafeSpeed = 30.0f;
inline constexpr float kStrafeResponse = 5.0f;
inline constexpr float kMaxBankDegrees = 40.0f;
inline constexpr float kBankResponse = 6.0f;
inline constexpr float kShipRadius = 1.8f;
inline constexpr float kMetersPerUnit = 10.0f / 4.65f;  // la nave mide 10 m; solo en los escenarios que miden en metros
inline constexpr float kMaxHull = 100.0f;
inline constexpr float kCrashDamage = 12.0f;
inline constexpr float kCrashDamagePerSpeed = 0.14f;
inline constexpr float kHullRepairDelay = 4.0f;  // sin golpes, antes de repararse solo
inline constexpr float kHullRepairRate = 7.0f;
inline constexpr float kKnockSpeed = 25.0f;  // rebote al chocar
inline constexpr float kSurfaceKnockSpeed = 9.0f;  // contra un planeta: al volver a caer ya aterriza
inline constexpr float kKnockDecay = 2.5f;
inline constexpr float kCrashSpeedKept = 0.25f;

// Gravedad. Los valores reales van de casi cero a miles de millones: elevarlos a
// kGravityCompression conserva el orden y permite sentirlos todos.
inline constexpr float kSolarGravity = 32.0f;  // en la superficie del Sol, unidades/s²
inline constexpr float kGravityCompression = 0.15f;
inline constexpr float kHoleLightSpeed = 300.0f;  // velocidad de la luz que fija la masa de los agujeros negros
inline constexpr float kPlanetGravity = 14.0f;    // superficie de los planetas del espacio profundo
inline constexpr float kPlanetReach = 5.0f;       // radios a los que deja de sentirse
inline constexpr float kEnginePower = 40.0f;      // gravedad que vence el motor al acelerar o frenar
inline constexpr float kTurboPower = 160.0f;
inline constexpr float kLandingSpeed = 15.0f;     // más rápido que esto es un choque
inline constexpr float kPathTime = 16.0f;         // segundos de trayectoria dibujada en caída libre
inline constexpr int kPathPoints = 160;

// Dentro de un agujero negro. Licencia de juego: la gravedad se suspende y se puede salir.
inline constexpr float kHoleExit = 5.0f;       // radios a los que la gravedad vuelve
inline constexpr float kHoleCore = 0.06f;      // no se pasa de aquí: el centro es la singularidad
inline constexpr float kHolePace = 0.45f;      // velocidad de crucero: parte de la distancia al centro por segundo
// Cámara lenta al caer: a r radios la nave avanza como mucho kHoleSlow * (r + (r - 1)²) radios
// por segundo. Sin ella, los últimos dos radios pasan en un parpadeo.
inline constexpr float kHoleSlow = 0.5f;
inline constexpr float kHoleSettle = 2.0f;     // rapidez con que se pierde la caída una vez dentro
// Lejos el motor rinde más, para recorrer un escenario tan grande.
inline constexpr float kHoleFar = 8.0f;        // radios desde los que empieza a rendir más
inline constexpr float kHoleFarPace = 5.0f;    // máximo
inline constexpr float kHoleStretch = 2.0f;   // cuánto se alarga la nave junto al centro
inline constexpr float kHoleFov = 35.0f;       // el campo se abre para que quede cielo a la vista

// Mareas. El radio de marea real sale de la masa y el tamaño de cada objeto. En los más
// compactos llega a miles de radios: aquí se acerca para que quepa en la escena.
inline constexpr float kRockTideReach = 4.5f;  // máximo, en radios del objeto
inline constexpr float kShipTideReach = 3.5f;
inline constexpr float kRockSoftness = 1.6f;   // cuánto se alarga justo al romperse
inline constexpr float kShipSoftness = 0.35f;
inline constexpr float kMaxStretch = 4.0f;
inline constexpr float kTideDamage = 12.0f;    // blindaje por segundo donde empieza a sentirse
inline constexpr float kPlungingShare = 0.05f; // asteroides en órbitas que pasan cerca del centro
inline constexpr int kMaxDebris = 1800;
inline constexpr int kDebrisPerRock = 130;
inline constexpr float kDebrisLife = 45.0f;
inline constexpr float kDebrisTrail = 0.035f;  // segundos de recorrido que abarca cada trazo
inline constexpr float kDiscFriction = 0.9f;
inline constexpr float kGasPerSecond = 32.0f;  // granos que pierde una estrella compañera
inline constexpr float kFlareTime = 5.0f;      // lo que tarda en apagarse un destello del disco

// Disparos
inline constexpr int kMaxProjectiles = 128;
inline constexpr float kFireInterval = 0.12f;
inline constexpr float kProjectileSpeed = 600.0f;  // se suma a la de la nave
inline constexpr float kProjectileLife = 1.5f;
inline constexpr float kAimDistance = 400.0f;      // donde convergen los dos cañones

// Efectos
inline constexpr int kMaxParticles = 2048;
inline constexpr float kExhaustPerSecond = 110.0f;  // partículas de cada propulsor
// Altura máxima, en píxeles, de la escena 3D; en ventanas mayores se amplía. Los textos no se reducen.
inline constexpr int kMaxRenderHeight = 720;
// Si se pierden cuadros, la escena 3D pasa a la siguiente fracción de esa altura.
inline constexpr float kRenderScales[] = {1.0f, 0.84f, 0.7f};
inline constexpr float kBloomStrength = 0.55f;
inline constexpr float kFovResponse = 4.0f;  // suavidad con que cambia el campo de visión
inline constexpr float kTurboFov = 14.0f;    // grados extra a máxima velocidad
inline constexpr float kTurboStreak = 0.10f;  // largo de las líneas de velocidad
inline constexpr float kShakeSize = 0.7f;

// Sonido, de 0 a 1
inline constexpr float kMasterVolume = 0.8f;
inline constexpr float kMusicVolume = 0.35f;
inline constexpr float kHearingDistance = 220.0f;  // a esta distancia suena a la mitad

// Cámara
inline constexpr float kCameraDistance = 11.0f;
inline constexpr float kCameraHeight = 3.0f;
inline constexpr float kCameraLookAhead = 25.0f;
inline constexpr float kCameraResponse = 9.0f;
inline constexpr float kCameraFov = 60.0f;
inline constexpr double kNearPlane = 0.5;
inline constexpr double kFarPlane = 20000.0;

// Universo
inline constexpr unsigned int kSeed = 20261228;
inline constexpr int kNearStars = 1500;
inline constexpr float kNearStarRange = 300.0f;
inline constexpr int kFarStars = 9000;
inline constexpr float kFarStarRange = 1500.0f;
inline constexpr int kPlanets = 30;
inline constexpr float kPlanetRange = 3500.0f;
inline constexpr float kPlanetMinRadius = 60.0f;
inline constexpr float kPlanetMaxRadius = 320.0f;
inline constexpr int kGalaxies = 45;
inline constexpr float kGalaxyRange = 9000.0f;
inline constexpr float kGalaxyParallax = 0.15f;  // se mueven menos: parecen mucho más lejanas
// Detrás y a la derecha del punto de partida: los planetas de enfrente se ven iluminados.
// Cielo de fondo, en assets/textures; cada destino puede pedir otro (panoramas).
inline constexpr const char* kSkyPanorama = "panorama_estrellas.jpg";
inline constexpr Vector3 kSunDirection{0.70f, 0.35f, 0.62f};
// Al alejarse esta distancia del origen, todo el mundo se recentra en la nave.
inline constexpr float kOriginShiftDistance = 1000.0f;

// Viajes entre destinos
inline constexpr float kTravelTime = 3.0f;  // el cambio de escena ocurre a la mitad
inline constexpr float kTravelFov = 50.0f;  // grados que se suman al campo de visión
inline constexpr float kTravelStarSpeed = 1400.0f;
inline constexpr float kNearStarStreak = 90.0f;
inline constexpr float kFarStarStreak = 420.0f;
inline constexpr float kMessageTime = 5.0f;

// Asteroides
inline constexpr int kAsteroids = 200;  // en el espacio profundo
inline constexpr float kAsteroidRange = 800.0f;
inline constexpr float kAsteroidMinRadius = 3.0f;
inline constexpr float kAsteroidMaxRadius = 24.0f;
inline constexpr float kAsteroidRadiusPerHit = 5.0f;  // los grandes resisten más disparos
inline constexpr float kAsteroidDrift = 3.0f;

}  // namespace config

# Reglas del proyecto

Nave de exploración del universo en 3D. El propósito es visitar objetos astronómicos: **no hay enemigos**. C++17, CMake, raylib 6.2 y nlohmann/json (`FetchContent`). Fedora, KDE Wayland, teclado latinoamericano.

## Forma de trabajo
- Una fase a la vez. Al terminar: compilar sin warnings, explicar cómo probarla y **esperar confirmación**. No hacer commits: los hace el usuario.
- Consultar `build/_deps/raylib-src/src/raylib.h` antes de usar una función de raylib.
- Pedir permiso antes de usar `sudo`. No agregar otras librerías aparte de raylib y nlohmann/json.

## Compilar
`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j && ./build/juego_naves`

## Estructura
- `src/main.cpp` solo crea `Game` y lo ejecuta.
- `src/core` (Game, Simulation, Config.h, AssetManager, ShaderMaterial, ChaseCamera, Input), `src/entities` (Ship, Projectile, Asteroid), `src/world` (Universe, BodyPainter, StarField, Planet, Galaxy, Skybox, Destination, Scene, SpriteCloud, SkyCapture, GravityLens), `src/systems` (Collision, Gravity, Tide, Debris, FrameBudget, Particles, Audio, PostProcess), `src/ui` (HUD, DestinationMenu, Fonts).
- `assets/`: solo licencias libres, registradas en `assets/CREDITOS.md`.

## Técnica
- Movimiento con `GetFrameTime()`; meta de 60 FPS.
- Cámara en tercera persona suavizada; mouse para yaw y pitch (±89°), `DisableCursor()`; probar en Wayland.
- Controles: W/S acelerar y frenar, A/D lateral, Shift turbo, F caída libre, clic disparar, Esc pausa. Sensibilidad e inversión de Y configurables.
- Plano lejano con `rlSetClipPlanes`. Universo sin fin con reubicación y *floating origin*.
- Skybox sin desplazamiento, estrellas 3D, galaxias como billboards, planetas como esferas con textura y luz.
- Instancing para asteroides; pools para proyectiles y partículas; sin reservar memoria en el bucle.
- Antes de `rlEnableDepthMask()`, vaciar el lote con `rlDrawRenderBatchActive()`: `EndBlendMode()` no lo hace si la mezcla ya era la normal.
- Los shaders admiten `#include "archivo.glsl"`, que resuelve `AssetManager`.
- En escenas con lente, `GravityLens` pinta todo el fondo (cielo, disco, compañera) y escribe profundidad; lo demás se dibuja encima. Usa `SkyCapture`, que se rellena al llegar.
- Los shaders pueden dar brillos mayores que 1: `PostProcess` los convierte en resplandor.
- Colisiones con esferas envolventes. Semilla aleatoria configurable.
- Recursos: cargar una vez, liberar al salir; si falta un archivo, usar una figura simple.

## Inmersión (fase 6)
- Motor con tono según velocidad, disparos, explosiones, música ambiental.
- Partículas en propulsores y explosiones; líneas de velocidad y más FOV con turbo; vibración al recibir daño.
- Shaders: bloom y atmósfera. HUD: velocidad, vida, mira y radar.

## Destinos (fase 5)
- `assets/destinos.json` define todo; agregar lugares no debe requerir tocar el código.
- Datos verificados con NASA o ESA, con su fuente. Si no hay cifra, `null`: no inventar. Marcar lo hipotético.
- Cada destino es una escena con su escala; se llega con un salto animado.

## Realismo (fases 6 a 9)
- Gravedad newtoniana; Paczyński–Wiita cerca de agujeros negros sin rotación. Todo lo que cae usa `GravityField::advance` (leapfrog con pasos variables).
- La masa de un agujero negro sale de su radio: `kHoleLightSpeed` es la velocidad de la luz del juego. Usarla también en la fase 8.
- Luz: geodésicas de Schwarzschild en GLSL, a media resolución si hace falta. Gusano con métrica de Ellis y dos skyboxes.
- Púlsares con haces giratorios; cuásares con disco de acreción y chorros.
- Si se exagera la física, indicarlo en la ficha (`nota`).

## Fases
1. Ventana y bucle principal (lista)
2. Cámara, mouse, movimiento y estrellas 3D (lista)
3. Skybox, planetas, galaxias y universo sin fin (lista)
4. Modelo de nave, disparos, asteroides y colisiones (lista)
5. Menú de destinos y viaje entre lugares (lista)
6. Aspecto realista de cada tipo de objeto, audio, partículas y HUD (lista)
7. Gravedad sobre la nave y los asteroides (lista)
8. Deformación de la luz: agujeros negros y de gusano (lista)
9. Deformación de la materia: mareas y discos de acreción (lista)
10. Optimización y ajustes: 60 FPS en todos los destinos (lista)

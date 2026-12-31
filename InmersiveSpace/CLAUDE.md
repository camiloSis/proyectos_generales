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
- `src/core` (Game, Simulation, Config.h, AssetManager, ShaderMaterial, ChaseCamera, Input), `src/entities` (Ship, Projectile, Asteroid), `src/world` (Universe, BodyPainter, StarField, Planet, Galaxy, Skybox, Destination, Scene, SpriteCloud, SkyCapture, GravityLens, Kerr, Ocean, Terrain, FrozenClouds, Snowfall, SkyPair, SkyPhotos, Frustum, TimeRoom, TimeGrid, MeshBuilder, RingShip, Habitat, Beacon, SpaceFlow, Ergosphere, Outflow, RingGate), `src/systems` (Collision, Gravity, Tide, HoleFlight, FallingProbe, PhysicalFall, MissionClock, SpinBall, Debris, FrameBudget, Particles, Audio, PostProcess), `src/ui` (HUD, DestinationMenu, PenroseMap, ErgosphereMap, Fonts).
- `src/scenes`: escenarios inspirados en Interstellar. `Scenario` es la interfaz (constructor carga, destructor libera), `FlightScenario` la base con nave y cámara, y `makeScenario` los crea. `Game` usa el escenario en vez de `Simulation` mientras se visita.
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
- Dentro del horizonte: vuelo libre sin gravedad (`HoleFlight`, que comparten `Simulation` y `Gargantua`). Es una licencia de juego: las licencias se anotan en el README.
- `blackhole.fs` traza desde un observador entre quieto y en caída libre (`stillnessAt`). La demo de origen, con validación, está en `prototipo/agujero_negro`.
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
11. Interior de los agujeros negros (lista)

## Escenarios inspirados en Interstellar
Todo generado por código (C++17, raylib, GLSL 330): sin modelos, texturas ni imágenes externas, salvo los panoramas del cielo (`SkyPair`; si falta alguno, cielo generado); no copiar fotogramas, música ni diseños de la película. Cada uno es independiente, está en el menú y en `destinos.json`, y usa una semilla fija. 60 FPS con resolución ajustable. Una fase a la vez, sin commits.
- E1 (lista). Interfaz `Scenario`, transición y dos cielos sin costuras; mirador para verlos
- E2 (lista). Gusano de Ellis junto a un Saturno procedural: bandas con ruido, anillos con huecos y sombra. `r² = l² + rho²`, `l'' = b² l / r⁴`, `phi' = b / r²`, con `l' = cos(psi)` y `b = r sin(psi)`; el signo de `l` al escapar decide el cielo. Se cruza en ambos sentidos.
- E3 (lista). Gargantúa: el shader de Schwarzschild con aspecto cinematográfico (disco fino, vetas, bloom), sin Doppler por defecto y con tecla para activarlo.
- E4 (lista). Planeta de agua: olas de Gerstner, reflejo del cielo, espuma y niebla; ola gigante periódica con aviso en el HUD que empuja la nave.
- E5 (lista). Planeta de hielo: terreno por bloques con ruido fractal y crestas según la posición, nubes congeladas, niebla, nieve y colisión; sin cortes entre bloques.
- E6 (lista). Teseracto: rejilla infinita de habitaciones y haces con instancing; cada celda es la misma habitación en otro instante. Representación artística.
- E7 (lista). Gargantúa con rotación (`Kerr`, `kerr.fs`): Kerr en coordenadas de Kerr-Schild, spin de 0 a 0,99 con las flechas; un toque de D muestra la sombra sin disco y con giro 0,99. Con spin 0 coincide con E3, que queda de respaldo. `filmdisc.glsl` es el disco que comparten los dos shaders; `kerr::orbitRate` y `orbitRate` de `kerr.fs` deben coincidir.

## Nuevas fases
Mismas reglas. Una a la vez y esperando confirmación.
- N1 (lista). Gusano junto a Saturno con túnel ajustable: `r = rho` si `|l| <= a`; si no, `r = sqrt((|l| - a)² + rho²)`; `l'' = b² r' / r³`, `phi' = b / r²`. Flechas para `a` y `rho`, y valores en el HUD. Con `a = 0` es el de Ellis; al aumentar aparecen imágenes repetidas.
- N2 (lista). Gargantúa con rotación: tecla R, "película" (sin Doppler, disco tenue en temperatura, sombra simétrica) o "realista" (Doppler, disco más caliente, spin alto). Masa de 100 millones de soles en `destinos.json`, usada por el HUD y las escalas. Con Kerr, sombra aplastada de un lado; con spin 0, circular.
- N3 (lista). Planeta de agua (`MissionClock`, en `Game`): HUD con tiempo de la nave y de la Tierra; 1 hora = 7 años (1 min = 42,6 días). Solo corre dentro de la escena y se conserva al salir. Olas de más de 1 km a escala de la nave.
- N4 (lista). Nave en anillo propia (`RingShip`), generada por código e inspirada en la Endurance: radio 32 m, una vuelta cada 11,4 s (cerca de 1 g), en órbita junto a Saturno frente al gusano. Gira con `GetFrameTime()`; el HUD muestra la gravedad simulada.
- N5 (lista). Estación giratoria (`SpinStation`, escena nueva, a pie): cilindro de 50 m de radio a 4 vueltas por minuto (0,9 g) con campo de béisbol. Pelota a unos 30 m/s, recta en el sistema inercial y curva desde dentro; tecla para alternar la vista, con estela.

## Fases de relatividad
Mismas reglas: una a la vez, sin commits. En las fórmulas, c = 1. Cada ficha dice si es `observado`, `teorico` o `licencia` (`evidencia` en `destinos.json`).
- N6 (lista). Sonda que se congela (`FallingProbe`, `Beacon`), en Gargantúa sin rotación, tecla G: `beta = sqrt(r_s/r)`, `dr/dtau = -beta`, `dt_obs = dtau / (1 - beta)`, `g = 1 - beta`; color enrojecido y brillo `g^4`. HUD: reloj de la sonda, propio y `g`; un pulso por segundo de su reloj. Se apaga sin verse cruzar.
- N7 (lista). El espacio como cascada (`SpaceFlow`, tecla C, Gargantúa sin rotación): vista activable con rejilla y partículas que caen a velocidad `beta`; marcar el horizonte, donde iguala a la de la luz.
- N8 (lista). Minimapa de Penrose (`PenroseMap`, tecla P) de la caída física (`PhysicalFall`, F con el mapa abierto), solo sin rotación: `dv/dtau = 1/(1 + beta)`, `V = exp(v/(2 r_s))`, `U = (1 - r/r_s) exp(r/r_s) / V`; dibujar `x = atan(V) - atan(U)`, `y = atan(V) + atan(U)` con horizonte, singularidad y cono de luz futuro a 45°. Vale para la caída física; en vuelo libre, "no disponible".
- N9 (lista). Ergosfera de Kerr (`Ergosphere`, `ErgosphereMap`, `kerr::dragAt`; tecla C), con `M = 1`: `r+ = 1 + sqrt(1 - a²)`, `r_E = 1 + sqrt(1 - a² cos²θ)`, `omega = 2 a r / ((r² + a²)² - a² (r² - 2r + a²) sin²θ)`. Dentro, los propulsores no detienen el giro respecto a las estrellas lejanas, pero se puede escapar. Límite en el HUD.
- N10 (lista). Agujero blanco (teórico; `WhiteHole`, `Outflow`): destino nuevo que expulsa materia y luz; ningún objeto entra. La ficha aclara que su gravedad atrae y que no se ha observado ninguno.
- N11 (lista). Anillo singular y antiverso (teórico y licencia; `RingGate`, `antiverse.fs`), en el destino de Kerr: anillo de radio `a` en el ecuador. Cruzar por dentro lleva a otro cubemap, donde la gravedad repele; tocarlo destruye la nave y reinicia. Se vuelve cruzando otra vez, sin saltos bruscos. Representación artística; la ficha dice que ese interior probablemente sea inestable.

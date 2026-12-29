# Nave de exploración del universo

Recorrido en 3D por objetos astronómicos, con C++17 y raylib 6.2.
El propósito es explorar: no hay enemigos.

## Dependencias (Fedora)

```bash
sudo dnf install gcc-c++ cmake git alsa-lib-devel mesa-libGL-devel libX11-devel \
  libXrandr-devel libXi-devel libXcursor-devel libXinerama-devel libatomic \
  wayland-devel libxkbcommon-devel
```

raylib y nlohmann/json se descargan solas al configurar (requiere internet la primera vez).

## Compilar y ejecutar

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/juego_naves
```

## Controles

| Control | Acción |
|---|---|
| Mouse | Girar (yaw y pitch) |
| W / S | Acelerar / frenar |
| A / D | Desplazamiento lateral |
| Shift | Turbo |
| F | Apagar o encender el motor (caída libre) |
| Clic izquierdo | Disparar (se puede mantener) |
| M | Menú de destinos |
| N | Silenciar o activar el sonido |
| Esc | Pausa y liberar el mouse (Q para salir) |

La sensibilidad, la inversión del eje Y y la semilla se cambian en `src/core/Config.h`.

## Gravedad

Al llegar, la nave está **anclada**: los motores la sostienen. Con el motor encendido, la
gravedad desvía el rumbo. En **caída libre** (F) solo quedan la inercia y la gravedad, y una
línea a trazos muestra el camino de los próximos segundos.

Para orbitar: gira 90° respecto al objeto, acelera hasta la velocidad que indica "Órbita" en
el panel y pulsa F. W o Shift encienden el motor; S frena hasta volver a anclarla. En los
planetas se puede aterrizar a menos de 15 de velocidad.

La atracción es newtoniana, y de Paczyński–Wiita en los agujeros negros. Las magnitudes están
comprimidas para que se sientan todas; se ajustan en `src/core/Config.h`.

## Luz curvada

En los agujeros negros, cada píxel sigue su rayo de luz por una geodésica de Schwarzschild
(`assets/shaders/blackhole.fs`): de ahí salen la sombra, la parte trasera del disco doblada
por encima y los anillos de Einstein. El agujero de gusano usa la métrica de Ellis
(`wormhole.fs`) y se puede cruzar en los dos sentidos. A los asteroides y estrellas cercanas
se les aplica la aproximación de lente delgada, solo con su imagen principal.

## Mareas

El radio de marea se calcula con la masa y el tamaño reales de cada destino: el límite de
Roche para las rocas, y 10 g de diferencia entre los extremos de una nave de 10 m. Los
objetos pequeños y densos (agujeros negros estelares, estrellas de neutrones) lo rompen
todo; los supermasivos se tragan los cuerpos casi enteros. Como en los compactos ese radio
mide miles de veces el objeto, en el juego se limita con `kRockTideReach` y
`kShipTideReach` (`src/core/Config.h`). Los restos rozan entre sí, caen en espiral y
avivan el disco.

## Rendimiento

La escena 3D se dibuja a un máximo de 720 líneas y se amplía a la ventana; los textos van a
resolución completa. Si se pierden varios cuadros en un segundo, `FrameBudget` baja la
resolución de la escena por pasos y la recupera cuando vuelve a ir fluido. Los pasos están en
`kRenderScales` y el máximo en `kMaxRenderHeight` (`src/core/Config.h`): con una tarjeta
gráfica dedicada se puede subir a 1080 o más.

## Modelo de la nave

`assets/models/ship.obj` se genera con `python3 tools/generar_nave.py`. Se puede
reemplazar por otro OBJ con el mismo nombre, con el frente hacia -Z y unas 5
unidades de largo. Registrar su origen en `assets/CREDITOS.md`.

## Sonidos

Los efectos y la música se generan con `python3 tools/generar_sonidos.py` (requiere numpy
y ffmpeg). Se pueden reemplazar por otros con el mismo nombre. Los volúmenes están en
`src/core/Config.h`.

## Destinos

Están en `assets/destinos.json`; se pueden agregar sin recompilar. Campos:

- `nombre`, `categoria`, `descripcion`, `nota` (opcional) y `fuentes` (lista de enlaces).
- `distancia`, `masa` y `radio`: `{"valor": 8.6, "unidad": "años luz"}`, o `null` si no
  hay un dato verificado. Opcionales: `prefijo`, `detalle` y `texto` (reemplaza a la cifra).
- `hipotetico`: `true` para lo que nunca se ha observado.
- `escena`: `tipo` (`agujero_negro`, `cuasar`, `pulsar`, `estrella`, `nebulosa`, `sistema`,
  `galaxia`, `gusano` o `libre`), `radio` y `llegada` en unidades del juego, `color`, y
  opciones según el tipo. Para el aspecto: `celdas` y `actividad` (0 a 1) en estrellas;
  `haces`, `chorros`, `viento` y `campo` (0 a 1) en púlsares; `textura` en planetas
  (`oceano`, `desierto`, `luna`, `hielo`, `gas_calido`, `gas_azul`, `lava`, `venus`, `marte`,
  `jupiter`, `saturno`, `urano` o `neptuno`) y `gravedad` en la superficie respecto a la
  Tierra. `asteroides`: `{"cantidad": 80, "desde": 560, "hasta": 1000}`. En `companera`,
  `estirada` (1 a 2) y `pierde_gas`; `disco_hasta` es el radio del disco en radios del agujero.
  Lo más simple es copiar una entrada parecida.

Una entrada con errores se omite y el motivo sale en la terminal. Los datos provienen
de NASA y ESA, y de artículos indexados en ADS cuando estas no dan la cifra.

## Estado

Las 10 fases están terminadas.

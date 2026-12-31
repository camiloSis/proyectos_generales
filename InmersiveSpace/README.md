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
| E | Acción del escenario, si tiene (la indica la barra inferior) |
| P | En Gargantúa: mostrar u ocultar el diagrama de Penrose. Con él abierto, F inicia una caída física |
| C | En Gargantúa: mostrar u ocultar el espacio cayendo como una cascada; en Gargantúa con rotación, la ergosfera |
| G | En Gargantúa: soltar una sonda, con la nave quieta; en el agujero blanco, lanzar una roca |
| R | En Gargantúa con rotación: modo película o realista; en la estación giratoria: a pie o desde el eje |
| Flechas izq. / der. | Giro del agujero negro, en Gargantúa con rotación; largo del túnel, en el gusano junto a Saturno |
| Flechas arriba / abajo | Radio del gusano junto a Saturno; fuerza del lanzamiento, en la estación giratoria |
| D (toque corto) | En Gargantúa con rotación: giro a 0,99 y sin disco, para ver la sombra aplanada por un lado; otro toque lo deshace. Mantenida, desplaza la nave |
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

El observador está quieto desde 5 radios o más; al acercarse pasa poco a poco a caer
libremente, y desde el horizonte cae del todo. Así la imagen no salta al cruzar.

## Dentro de un agujero negro

Al cruzar el horizonte la nave sigue volando y se ve el interior: la sombra ocupa cada vez
más vista y la luz de fuera se junta en el lado contrario al centro. Para salir, date la
vuelta y acelera. Los agujeros de masa estelar (Cygnus X-1, Gaia BH1) no dejan llegar: su
marea destruye la nave antes. En los supermasivos se entra sin daño.

### Licencias de juego

Esto **no** es física real; se hizo así para poder explorar:

- **Se puede salir del horizonte.** En la realidad nada sale, ni la luz: dentro, acercarse al
  centro es tan inevitable como que pase el tiempo.
- **La gravedad se suspende** sobre la nave desde que cruza el horizonte hasta que se aleja a
  5 radios (`kHoleExit`). La velocidad de la caída se va perdiendo una vez dentro.
- **La caída final va en cámara lenta** (`kHoleSlow`): a la velocidad del juego, los últimos
  radios pasarían en un parpadeo.
- **El motor rinde más lejos del agujero**, hasta 5 veces (`kHoleFarPace`), para poder recorrer
  un escenario tan grande.
- **No se llega a la singularidad.** La nave resbala a 0,06 radios del centro (`kHoleCore`). En
  la realidad, en Sagitario A* se llegaría en poco más de un minuto, como máximo.
- **La imagen no depende de la velocidad de la nave.** Es la que vería alguien en caída libre
  en ese punto. El cielo no cambia de color ni de brillo, y el del disco está limitado.
- **El estiramiento junto al centro** es un efecto visual y no hace daño.
- **Los chorros, asteroides y restos** no se dibujan desde dentro.

El panel avisa con "DENTRO DEL HORIZONTE" y la ficha de cada agujero negro también lo dice.
La demo original, con el modo de caída física, está en `prototipo/agujero_negro`.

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
- `evidencia`: `observado`, `teorico` (la física lo permite, pero no se ha visto) o `licencia` (lugar o
  aspecto inventado para el juego). Es obligatorio y se muestra en la ficha.
- `escena`: `tipo` (`agujero_negro`, `cuasar`, `pulsar`, `estrella`, `nebulosa`, `sistema`,
  `galaxia`, `gusano`, `libre`, `mirador`, `gusano_saturno`, `gargantua`, `planeta_agua`, `planeta_hielo`, `teseracto`,
  `estacion_giratoria` o `agujero_blanco`), `radio` y `llegada` en unidades del juego, `color`, y
  opciones según el tipo. Para el aspecto: `celdas` y `actividad` (0 a 1) en estrellas;
  `haces`, `chorros`, `viento` y `campo` (0 a 1) en púlsares; `textura` en planetas
  (`oceano`, `desierto`, `luna`, `hielo`, `gas_calido`, `gas_azul`, `lava`, `venus`, `marte`,
  `jupiter`, `saturno`, `urano` o `neptuno`) y `gravedad` en la superficie respecto a la
  Tierra. `asteroides`: `{"cantidad": 80, "desde": 560, "hasta": 1000}`.
  `giro` (0 a 0,99), solo en `gargantua`, es el del modo realista: con él la luz sigue la métrica de Kerr; sin él, el agujero no
  rota. En `companera`, `estirada` (1 a 2) y `pierde_gas`; `disco_hasta` es el radio del disco en radios del agujero.
  `panoramas`: `{"este": "a.jpg", "otro": "b.jpg"}`, el cielo de este universo y el del otro:
  imágenes equirectangulares (2:1) JPG o PNG de `assets/textures`. Sin `este` se usa el mapa de
  estrellas; `otro` solo vale en los gusanos, el mirador y Gargantúa, y `antiverso`, en Gargantúa con rotación. Si la imagen falta o no es
  2:1 se genera un cielo, y el motivo sale en la terminal.
  `cielo`: cómo se ve el fondo, en los destinos que no son gusanos ni escenarios: `vista`
  (`[derecha, arriba, inclinación]` en grados: qué parte del panorama queda al frente), `brillo`,
  `tono` (color) y `fotos`, cada una con `imagen` (de `assets/textures/fotos`), `direccion`
  (`[derecha, arriba]`; la nave llega mirando a `[0, -17]`), `tamano` en grados, `giro` y `brillo`.
  Lo más simple es copiar una entrada parecida.

Una entrada con errores se omite y el motivo sale en la terminal. Los datos provienen
de NASA y ESA, y de artículos indexados en ADS cuando estas no dan la cifra.

## Escenarios inspirados en Interstellar

Lugares inventados, generados por código (salvo los cielos, que son imágenes reales) y sin material de la película. Están en el menú, en la
categoría "Inspirados en Interstellar". Cada uno es una clase de `src/scenes` que carga sus
recursos al llegar y los libera al salir.

- **Mirador de los dos universos:** el cielo completo, sin nada delante. E cambia de universo.
- **Gusano junto a Saturno:** un agujero de gusano que se cruza en los dos sentidos. Las flechas
  izquierda y derecha cambian la semilongitud del túnel (`a`, de 0 a 400) y arriba y abajo, el radio
  de la garganta (`rho`, de 45 a 180). Con `a` = 0 es el de Ellis; con un túnel largo la luz da más
  vueltas dentro y el otro universo se ve repetido en anillos.
  Saturno (`saturn.glsl`) se dibuja dentro del trazado de rayos: por eso el gusano también lo
  deforma, y desde el otro universo se ve a través de la garganta. Lejos de los dos, el motor
  rinde hasta 4 veces más. Los anillos se pueden atravesar; el planeta, no.
  Licencias de juego: el túnel no cabe en el espacio plano por el que vuela la nave, así que su largo
  se recorre en los 2,5 radios junto a la garganta; a menos de un radio de la garganta (en este gusano y en el de Ellis) la
  distancia `l` se suaviza, porque con la exacta la imagen daba un salto al cruzar; Saturno está
  mucho más cerca del gusano y gira en 4 minutos, no en unas 10,7 horas.
- **Nave en anillo:** acompaña al gusano junto a Saturno. Es un diseño propio hecho por código
  (`RingShip`): doce módulos en un aro de 32 m de radio que da una vuelta cada 11,4 s. El panel
  muestra la gravedad que sentiría su tripulación, `(2π/T)² · R` = 0,99 g. Se puede volar entre sus
  brazos; al rozarla, la nave rebota sin perder blindaje. Licencias: el vaivén frente al gusano
  tiene la forma de una órbita relativa real, pero no su ritmo, y el gusano no deforma su imagen ni
  la muestra desde el otro universo.
- **Gargantúa:** el trazado de `blackhole.fs` con aspecto cinematográfico: disco fino, vetas y
  resplandor. E activa o quita el efecto Doppler y el corrimiento gravitatorio, que por defecto
  no se muestran. La gravedad y el interior funcionan como en los demás agujeros negros
  (`HoleFlight`), con las mismas licencias.
  Con G, la nave quieta suelta otra nave sin tripulación (`FallingProbe`) que cae con velocidad `β = √(r_s/r)`. Un
  segundo de su reloj se ve durar `1/(1 − β)`, así que sus destellos se espacian y su giro se frena; su luz llega con
  `g = 1 − β`, más roja y `g⁴` veces menos intensa (`Beacon`). Nunca se la ve cruzar.
  Un visor la muestra ampliada, con una raya por cada destello visto; en la escena su tamaño también
  está exagerado. "Tu reloj" es
  el de alguien muy lejano: a 17 radios el real iría un 3 % más lento. Si mueves la nave, las
  lecturas no cambian, aunque en la realidad sí lo harían.
  Con C se ve el espacio caer como una cascada (`SpaceFlow`, coordenadas de Painlevé-Gullstrand): la
  rejilla y las partículas bajan a `β` veces la velocidad de la luz, y entre dos anillos pasa siempre
  el mismo tiempo. La esfera verde es el horizonte, donde `β = 1`; dentro, en rojo, el espacio cae más
  rápido que la luz. Es un diagrama: se dibuja sin la curvatura de la luz, y por eso la esfera es más
  pequeña que la sombra. En la realidad tampoco se vería lo que hay dentro.
  Con P se abre un diagrama de Penrose (`PenroseMap`): la luz va siempre a 45°, y el cono amarillo es
  todo lo que puede pasarle a la nave. Vale para la caída física (`PhysicalFall`), que empieza con F
  y el mapa abierto: `dr/dτ = −β` y `dv/dτ = 1/(1 + β)`, hasta la singularidad. Dentro del horizonte el
  cono solo toca la singularidad. El interior dura unas décimas de segundo, así que se ve en cámara
  lenta, y el panel dice cuánto. En vuelo libre el mapa figura como no disponible, porque salir del
  horizonte no tiene lugar en él. El origen de `v` es arbitrario: aquí es 0 al cruzar.
- **Gargantúa con rotación:** el mismo lugar con un agujero que gira, de 0 a 0,99 del máximo; las
  flechas lo cambian. `kerr.fs` integra las geodésicas de Kerr en coordenadas de Kerr-Schild, que no
  fallan en el horizonte, y `Kerr.cpp` da el observador, los horizontes y la última órbita estable,
  donde empieza el disco. Con giro 0 la imagen es la de Gargantúa. Si el shader no carga, se usa
  `blackhole.fs`, sin giro. Es el destino más pesado: cerca y con mucho giro puede bajar la resolución.
  R alterna entre dos modos. **Película:** sin Doppler, sin giro (sombra redonda) y con el disco
  anaranjado de siempre. **Realista:** giro 0,99, Doppler y color según la temperatura, que baja hacia
  afuera como `r^(-3/4)` desde 12 000 K. La masa, 100 millones de soles, sale de `destinos.json` y da la
  escala: un radio de Schwarzschild son 1,97 unidades astronómicas, y el HUD muestra la distancia en ellas.
  Licencias de juego: los 12 000 K se eligieron por el color, porque un disco real sería mucho más
  caliente, y su brillo está comprimido para que no se queme; la gravedad sobre la nave sigue siendo la de Paczyński–Wiita, medida desde el
  horizonte achatado; más allá del horizonte interior se muestra lo que se
  ve desde su borde, porque allí la métrica deja de ser fiable; el giro cambia a voluntad, y el disco
  se acomoda al instante. La vista de la sombra (D) quita el disco y aclara un poco el cielo para que
  se distinga el borde.
  **Ergosfera** (`Ergosphere`, `ErgosphereMap`, tecla C): el espacio gira y arrastra la nave a
  `ω = 2ar / ((r² + a²)² − a²Δ sin²θ)`, con `M = 1`. Fuera de `r_E = 1 + √(1 − a² cos²θ)` el motor puede
  anular ese giro; dentro, el mínimo posible es el de un rayo de luz lanzado en contra, que ya es
  positivo. La nave, su rumbo y la cámara giran juntos, y por eso son las estrellas las que dan vueltas.
  Licencias: con el motor encendido, la gravedad nunca gasta más del 60 % de su potencia, para poder
  salir; dentro del horizonte el arrastre se desvanece; y el dibujo no se curva con la luz.
  **Anillo singular y antiverso** (`RingGate`, `antiverse.fs`): con giro, la singularidad es un anillo de
  radio `a` en el ecuador. Dentro del horizonte aparece poco a poco; su hueco se cruza, y al otro lado hay otro
  cielo y la gravedad repele. Tocar el anillo destruye la nave y la devuelve al punto de llegada. Con
  poco giro el anillo es demasiado pequeño para pasar. Es teórico y con licencias: un interior así probablemente
  sea inestable; el cielo del antiverso es el nuestro con los colores cambiados; la imagen es artística, no
  un trazado exacto; y la repulsión es más suave que la real (la cuarta parte, y nula en el centro).
- **Agujero blanco:** (`WhiteHole`, `Outflow`) destino teórico. `blackhole.fs` traza los mismos rayos que en un
  agujero negro, pero donde habría sombra se ve la luz que sale del horizonte. La gravedad atrae como la de
  un agujero negro de la misma masa. Nada entra, sin necesidad de una pared: hacia dentro no se puede
  avanzar más rápido que la luz, que allí va a `(1 − β) c`, y eso se anula en el horizonte. La
  materia sale a `β c` y la gravedad la frena. Con G se lanzan rocas para probarlo. Licencias: la expulsión,
  los colores y que la materia arrastre las rocas; el motor vence la gravedad junto al horizonte; y lejos
  la nave supera la velocidad de la luz, como en todo el juego.
- **Planeta de agua:** mar sin orillas con olas de Gerstner, espuma, bruma y el cielo reflejado
  (`Ocean`). La fórmula de las olas está en `waves.glsl` y en `Ocean.cpp`, y deben coincidir:
  así la nave toca el agua que se ve. Cada 107 segundos pasa una ola gigante, con aviso en
  pantalla, que arrastra a la nave si vuela bajo. Mide de 1,05 a 1,38 km: la escala sale de tomar la
  nave por una de 10 m (`kMetersPerUnit`). La nave no se hunde ni pierde blindaje.
  Mientras estás allí, una hora a bordo son 7 años en la Tierra (un segundo, unas 17 horas). El reloj
  (`MissionClock`) muestra los dos tiempos; fuera del planeta ambos corren igual y la diferencia se
  conserva hasta cerrar el juego. Se puede ver en la pausa.
- **Planeta de hielo:** terreno sin fin (`Terrain`) con ruido fractal y crestas, en bloques que
  se generan según la posición; los vecinos comparten los vértices del borde y no dejan grietas.
  Las nubes congeladas (`FrozenClouds`) y el suelo son sólidos: por debajo de 15 de velocidad se
  aterriza, por encima se choca y se pierde blindaje.
- **Teseracto:** representación artística. Una rejilla sin fin de habitaciones (`TimeGrid`), todas
  la misma malla (`TimeRoom`) dibujada con instancing; `timeroom.vs` mueve cada objeto según el
  instante de su celda. Cada paso a la derecha suma una hora; hacia arriba, un día; hacia el
  fondo, diez minutos. E cambia el paso del tiempo: normal, rápido, detenido o al revés.
- **Estación giratoria:** se recorre a pie (WASD y Shift para correr), a escala 1 unidad = 1 m. Un
  cilindro (`Habitat`) de 50 m de radio y 150 m de largo gira 4 veces por minuto: en el suelo se
  sienten `ω²R` = 0,89 g, y al correr cambia: más a favor del giro y menos en contra. El clic
  lanza una pelota a 30 m/s (de 10 a 40 con las flechas) y E alterna entre la vista que gira con la
  estación y la inercial. En el aire la pelota (`SpinBall`) solo tiene inercia, así que va recta; la
  estela guarda el ángulo de la estación en cada punto, y por eso la misma trayectoria se dibuja
  curva desde dentro. Lanzada en horizontal a unos 21 m/s contra el giro, casi flota.
  Las bases y el montículo están a las distancias reglamentarias. Licencias: no se calcula el aire,
  que gira con la estación y desviaría un poco la pelota; de lejos la pelota se dibuja más grande.

## Cielos

El fondo son imágenes reales, convertidas a cubemap (`SkyPair`, `skypano.fs`): el mapa de estrellas
de NASA SVS en general, la Vía Láctea de ESO en agujeros negros, cuásares y algún destino más, y el
cielo infrarrojo de NASA para el otro universo. Cada destino mira a otra parte del cielo, y muchos
tienen detrás fotos de nebulosas y galaxias de Hubble, ESO y NASA (`SkyPhotos`): son reales, pero su
tamaño y su posición están elegidos por estética. Todas muestran el cielo visto desde la Tierra, también en los destinos
lejanos. Origen y licencias en `assets/CREDITOS.md`. Si falta una imagen, `skygen.fs` genera el cielo
por código. Los planetas de agua y de hielo tienen atmósfera propia, y el teseracto, su propio fondo.

## Estado

Terminadas las 11 fases del juego, los escenarios inspirados en Interstellar (E1 a E7) y sus
ampliaciones (N1 a N5).

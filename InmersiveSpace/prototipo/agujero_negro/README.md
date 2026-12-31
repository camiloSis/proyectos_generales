# Agujero negro de Schwarzschild

Demo independiente (C++17, raylib 6.2, GLSL 330): la caída a un agujero negro sin rotación de
4,3 millones de masas solares, con un rayo de luz por píxel. También se puede pilotar la nave y
cruzar el horizonte en los dos sentidos.

Para ver la marea, la rotura de una sonda y lo que ve un observador lejano está
[`laboratorio_agujero`](../laboratorio_agujero), que usa una copia de este shader.

## Compilar y ejecutar

```bash
cmake -S . -B build
cmake --build build -j
./build/agujero_negro
```

Si el proyecto principal ya descargó raylib en `../../build`, se reutiliza esa copia; si no,
se descarga raylib 6.2.

```bash
./build/agujero_negro --validar                    # compara con resultados exactos
# r, giro y cabeceo en grados, observador quieto (0/1), Doppler (0/1), cine (0/1)
./build/agujero_negro --captura foto.png 5 0 0 0 1 0
```

## Modos

| Modo | Qué hace | Tecla |
|---|---|---|
| Caída física | Al abrir: cae sola desde 20 r_s hasta 0,05 r_s, pasando por el horizonte | |
| Vuelo libre | La nave se pilota y puede entrar y salir | F |
| Observador quieto | Distancia fija, siempre fuera del horizonte | E |

Pulsando F o E otra vez se vuelve a la caída. Desde el vuelo libre sigue donde esté la nave; desde el
observador quieto, donde se había dejado.
**C** cambia el aspecto a cinematográfico en cualquiera de los tres.

## Controles

| Tecla | Acción |
|---|---|
| Mouse | Mirar alrededor; en vuelo libre, orientar la nave |
| F | Caída física o vuelo libre |
| W / S / A / D | Vuelo libre: avanzar, retroceder y a los lados |
| Shift | Vuelo libre: turbo |
| V (mantener) | Mirar hacia atrás |
| Espacio | Pausar la caída y el disco |
| Flechas | Velocidad del tiempo, de 0,05 a 20 veces la normal |
| R | Reiniciar |
| 1 / 2 / 3 | Calidad: media resolución (inicial), dos tercios o completa |
| C | Modo cinematográfico sí o no; no cambia el movimiento |
| T | Doppler sí o no; el aspecto cinematográfico nunca lo lleva |
| E | Observador quieto o caída |
| Rueda | Con el observador quieto, distancia |
| Esc | Soltar o capturar el mouse |
| Q | Salir |

El panel muestra la distancia, la velocidad, el tiempo propio, lo que falta para el horizonte y la
singularidad, y el ritmo del tiempo.

## Física

Con `c = 1` y `r_s = 1`; para esta masa, `r_s/c` son 42,4 s.

| | |
|---|---|
| Caída desde el reposo en el infinito | `beta = sqrt(1/r)`, `dr/dtau = -beta` |
| Tiempo propio hasta la singularidad | `2/3 r^(3/2)`; desde el horizonte, 28,2 s |
| Trayectoria de la luz, con `u = 1/r` | `d²u/dphi² = 3/2 u² - u` |
| Parámetro de impacto crítico (borde de la sombra) | `b_c = 3 sqrt(3)/2` |
| Corrimiento del cielo para quien cae | `g = 1/(1 + beta cos(a))`, con `a` medido desde la dirección hacia afuera |
| Giro del disco | `omega = sqrt(1/(2 r³))`, entre 3 y 12 r_s |
| Brillo | proporcional a `g⁴` |

## Cómo se dibuja

1. `cielo.fs` genera al empezar un cubemap HDR de estrellas, Vía Láctea y nebulosas. Guarda
   brillo, temperatura y líneas de emisión en vez de colores, para aplicar bien el corrimiento g.
2. `agujero_negro.fs` sigue el rayo de cada píxel y escribe luz lineal en una textura HDR.
   Junto al borde de la sombra promedia cinco rayos: el anillo de fotones es más fino que un píxel.
3. `brillo.fs` y `desenfoque.fs` calculan el resplandor.
4. `composicion.fs` lo suma y aplica el tone mapping a la resolución de la ventana.

## Modo cinematográfico

Solo cambia la imagen: el movimiento y el trazado de rayos son los mismos.

- **Observador.** Quieto para r ≥ 5. Quieto no se puede llegar al horizonte: a r = 1,5 la sombra
  ya ocupa medio cielo y en r = 1 lo tapa todo. Por eso entre r = 5 y 1 pasa poco a poco a caer
  (`fisica::quietud`), y la sombra crece sin encoger ni saltar.
- **Disco.** Sin Doppler ni corrimiento, simétrico, con colores elegidos a gusto y vetas de ruido
  estirado en la dirección de giro.
- **Anillo de fotones.** Se pinta como una línea suave de ancho constante, para que no se vea
  punteado. En realidad su ancho cambia alrededor de la sombra.
- **Estelas.** Son un efecto: las estrellas lejanas no se moverían así al avanzar.
- **Imagen.** Resplandor en seis resoluciones (`reducir.fs`, `ampliar.fs`) y curva ACES.

## Decisiones

- **Vuelo libre.** Salir del horizonte es una licencia de juego, y el panel lo dice. La imagen es
  siempre la que vería un observador en caída libre en ese punto: no depende de la velocidad de
  la nave, y por eso no hay saltos al cruzar.
- **Campo de visión.** Pasa de 70° a 100° entre r = 1,8 y 0,3 (en el modo cinematográfico, de 70° a
  112° entre 5 y 0,3), y en la caída la cámara se inclina hacia el borde de la sombra. Sin eso, de frente todo sería negro desde r = 0,5.
- **Observador quieto.** El cielo se dibuja sin corrimiento (E = 1). Para el Doppler del disco
  se usa la energía real, `sqrt(1 - r_s/r)`; con E = 1 el resultado sería incorrecto.
- **Ritmo del tiempo.** Es proporcional al tiempo que falta: lejos pasan minutos por segundo y
  al final hay cámara lenta. El factor real siempre está en el panel.
- **Pausa.** Detiene también el disco: quien cae libremente no puede quedarse quieto.
- **Precisión.** Dentro del horizonte, `du/dphi` se corrige con la cantidad conservada
  `(du/dphi)^2 + u^2 - u^3 = E^2/(r s)^2`, porque 32 bits no alcanzan.

## Lo que no es exacto

- La temperatura del disco (4600 K como máximo), su textura y su opacidad son ilustrativas.
- El disco se ve en un mismo instante: no se tiene en cuenta que la luz de cada parte tarda
  distinto en llegar.
- Los colores de las nebulosas están suavizados: un color espectral puro no cabe en la pantalla.
- Al dibujar el cielo, el corrimiento se limita a g = 8; en el borde de la zona negra tiende
  a infinito.
- El estiramiento de la nave es un efecto visual. En el horizonte, la diferencia de gravedad
  entre los extremos de una nave de 10 m es de unos 0,006 m/s².

## Validación

`--validar` compara el shader con cálculos hechos aparte:

- **Caída:** el tiempo propio, integrado numéricamente.
- **Sombra:** su tamaño para quien está quieto y para quien cae, también dentro del horizonte.
- **Horizonte:** la imagen no salta al cruzarlo.
- **Rayos:** dirección final, y radio y `g` en el disco, frente a otro cálculo con ecuaciones y
  coordenadas distintas y en doble precisión.

## Código

| Archivo | Contenido |
|---|---|
| `shaders/agujero_negro.fs` | Toda la física de la luz, el disco y las estelas |
| `src/Trazador` | Pasa los datos al shader; niveles de calidad |
| `src/Recursos` | Cubemap del cielo y texturas HDR |
| `src/Posproceso` | Resplandor y tone mapping |
| `src/Demo` | Caída, vuelo libre, controles y panel |
| `src/Nave` | La nave y su propulsor |
| `src/Fisica.h` | Fórmulas de la caída y de la sombra |
| `src/Validacion` | Comprobaciones de `--validar` |

El cielo es procedural. La fuente es Open Sans (Apache 2.0, `fonts/OpenSans-LICENSE.txt`).

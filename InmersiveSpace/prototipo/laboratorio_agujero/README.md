# Laboratorio de agujeros negros

Demo independiente (C++17, raylib 6.2, GLSL 330). Suelta una sonda de 2 m hacia un agujero negro
sin rotación y muestra cómo la marea la estira y la rompe, qué se ve desde a bordo y qué ve
alguien lejano.

## Compilar y ejecutar

```bash
cmake -S . -B build
cmake --build build -j
./build/laboratorio_agujero
```

Si el proyecto principal ya descargó raylib en `../../build`, se usa esa copia; si no, se descarga.

```bash
./build/laboratorio_agujero --validar    # compara la simulación con soluciones de referencia

# archivo, masa (soles), umbral (g), r (km),
# vista (0 menú, 1 a bordo, 2 lejano, 3 lateral, 4 todas), lente (0/1), disco (0/1)
./build/laboratorio_agujero --captura foto.png 10 10 300 4 1 1
```

## Uso

En el menú se elige el agujero, la vista y las opciones. Con un umbral de 10 g:

| Agujero | Masa | Qué pasa |
|---|---|---|
| Estelar | 10 soles | Se rompe fuera, a unos 3780 km (r_s = 29,5 km) |
| Intermedio | 20 000 soles | Cruza entera y se rompe dentro, a 0,81 r_s |
| Supermasivo | 4,3 millones de soles | Cruza entera; no se rompe hasta 0,022 r_s |

En el panel se ajustan la masa (de 10 a 4,3 millones de soles) y el umbral; al cambiarlos, la caída
vuelve a empezar.

| Tecla | Acción |
|---|---|
| M o Esc | Abrir el menú; con él abierto, Esc continúa la caída |
| Enter | En el menú, soltar la sonda |
| V, o 1 a 4 | Cambiar de vista |
| Espacio | Pausa |
| R | Reiniciar |
| Izquierda / derecha | Masa |
| Arriba / abajo | Ritmo del tiempo |
| A | Ritmo automático o manual |
| L | Lente gravitacional sí o no |
| D | Disco de acreción sí o no |

En automático, el tiempo va más lento cuanto menos falta para el final. En manual se elige en escala
logarítmica, de 10 millones de veces más lento a 100 veces más rápido.

## Vistas

1. **A bordo.** Dos cámaras que caen con la sonda, hacia el agujero y hacia atrás, con aberración y
   Doppler: el cielo se vuelve azul de frente y rojo por detrás.
2. **Observador lejano.** La sonda emite luz azul, que contrasta con el disco. Al acercarse al
   horizonte llega cada vez más roja y débil, hasta quedar negra: nunca se la ve cruzar. "Así sale"
   y "Así llega" comparan los colores.
3. **Lateral.** El estiramiento, el horizonte y el punto de rotura.
4. **Todas a la vez.** Aquí hay dos tiempos: el de la sonda, que cruza, y el del observador, que la
   ve congelarse.

## Física

| | |
|---|---|
| Radio del horizonte | `r_s = 2GM/c²` |
| Caída desde el reposo en el infinito | `beta = sqrt(r_s/r)`, `dr/dtau = -beta c` |
| Marea a lo largo y a los lados | `+2GM x/r³`, `-GM y/r³` |
| Rotura | cuando `2GM L/r³` entre los extremos supera el umbral |
| Reloj del observador | `dt = dtau/(1 - beta)` |
| Corrimiento y brillo | `g = 1 - beta`, brillo proporcional a `g⁴` |
| Luz | geodésicas de Schwarzschild, un rayo por píxel |

La sonda tiene 32 segmentos y se parte por mitades: cada trozo aguanta hasta que su propia marea
supera el umbral. Después cada fragmento cae libremente.

## Licencias que se toma

- La sonda está muy ampliada. En la vista lateral también se exagera su deformación antes de romperse.
- En la vista lejana las distancias están comprimidas, y la sonda está muy expuesta y con el color
  saturado. Su luz de partida sí es proporcional a `g⁴`.
- El disco gira más despacio de lo que debería, porque a su ritmo real solo parpadearía. Sus colores
  son ilustrativos.
- Sin lente la luz va recta y solo quedan la aberración y el Doppler. A bordo, la lente vuelve sola
  por debajo de 1,8 r_s, porque dentro del horizonte ese caso no tiene sentido.
- La caída se detiene a 0,02 r_s: más adentro las fórmulas de marea dejan de valer para la sonda.
- Tras la rotura la cámara sigue cayendo por el centro, y desde a bordo no se dibujan los fragmentos.

## Código

| Archivo | Contenido |
|---|---|
| `Fisica.h` | Fórmulas, en unidades del SI |
| `Sonda` | Caída, marea y rotura |
| `Observador` | Lo que ve el observador lejano, y cuándo |
| `Trazador`, `Recursos` | Shader de la lente, resplandor y cielo |
| `VistaABordo`, `VistaLejana`, `VistaLateral` | Las tres vistas |
| `Menu`, `Interfaz` | Menú, botones, controles y colores |
| `Laboratorio` | Une todo: teclas, ritmo del tiempo y panel |
| `Validacion` | Comprobaciones de `--validar` |

Los shaders vienen de `../agujero_negro`, sin su modo cinematográfico y con la lente activable. El
cielo es procedural. La fuente es Open Sans; su licencia está en `fonts/OpenSans-LICENSE.txt`.

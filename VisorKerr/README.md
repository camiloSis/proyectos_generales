# Visor de agujeros negros de Kerr-Newman

Dibuja un agujero negro con giro y carga siguiendo, píxel a píxel, el camino de la luz en la GPU.

**Estado:** etapas 1 a 4 terminadas, y el primer plan de la 5: exportar imágenes grandes y video.

## Compilar

```bash
sudo dnf install gcc-c++ cmake glfw-devel libepoxy-devel mesa-libGL-devel
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/visor_kerr
```

La primera vez descarga con `FetchContent` Dear ImGui (la interfaz) y `stb` (lectura y escritura de imágenes).

## Usar el programa

| Control | Acción |
|---|---|
| W, S, A, D | Avanzar, retroceder y moverse a los lados |
| E, Q | Subir y bajar |
| Arrastrar con el mouse | Mirar |
| Rueda | Cambiar la velocidad |
| F1 | Ocultar o mostrar la interfaz |
| F5 | Volver a leer los shaders. Si tienen un error, sigue con los anteriores y muestra el archivo y la línea |
| Esc | Salir |

La cámara avanza más despacio cuanto más cerca está del horizonte, y no puede entrar en él.

En el panel de la derecha, al dejar el mouse sobre un control aparece su explicación, y con Ctrl+clic se
escribe el valor. Mientras se usa el panel, la cámara no se mueve. Los valores predefinidos cambian el
giro y dejan la carga en 0. La masa no cambia la imagen: solo convierte las distancias a km.

**Guardar** y **Cargar** usan un archivo de texto con una línea `clave=valor` por parámetro, incluida la
cámara. **Capturar** guarda un PNG a resolución completa y sin la interfaz. Los dos van a la carpeta
desde donde se abrió el programa.

Los parámetros también se pueden dar al abrirlo; `--ayuda` los lista todos:

```bash
./build/visor_kerr --giro 0.998 --disco_exterior 20 --escala 0.7
./build/visor_kerr --giro 1.183 --distancia 8 --altura 80 --modo 3   # el otro lado del anillo
./build/visor_kerr --parametros parametros.txt                      # los guardados desde el panel
./build/visor_kerr --captura imagen.png --ancho 7680 --alto 4320     # guarda una imagen y termina
./build/visor_kerr --recorrido recorrido.txt --video vuelta.mp4      # exporta un video y termina
./build/visor_kerr --medir 30 --escala 1                             # tiempo por cuadro
```

`--escala` es la resolución interna de la ventana, de 0.25 a 1. Empieza en 0.5; las capturas salen
siempre completas.

### Imágenes y video

En **Exportar** se elige el tamaño, hasta 8K, y las muestras por píxel, que suavizan los bordes: 2 por
lado son 4 en total y tardan 4 veces más.

Para un video, en **Recorrido**: coloca la cámara y pulsa **Agregar punto**; muévela, elige los segundos
del tramo y agrega otro. Cada punto guarda también los demás valores, así que el giro puede cambiar por
el camino. **Reproducir** lo muestra en la ventana y **Exportar video** lo guarda. Entre dos puntos la
cámara gira por el lado corto: para una vuelta completa hacen falta al menos tres tramos.

Los cuadros quedan numerados en una carpeta junto al video, por si se quieren unir de otra forma; se
puede borrar. Hace falta `ffmpeg` con `libx264`.

El recorrido se guarda en un archivo de texto. Cada punto parte de los valores del anterior:

```
punto=0
distancia=40
vuelta=-90
punto=5
distancia=15
vuelta=30
giro=0.998
```

### Rendimiento

El panel cuesta unos 0.1 ms por cuadro. Si va lento, lo primero es bajar la escala interna.

En una Intel Graphics (RPL-P) con Mesa 26.3.2, disco visible, calidad 0.2 y sin esperar al monitor:

| Escena | 1280 × 720 | Con escala 0.5 |
|---|---|---|
| Giro 0.9, distancia 30 | 42 ms (24 FPS) | 12 ms (87 FPS) |
| Giro 1.183, distancia 30 | 98 ms (10 FPS) | 29 ms (34 FPS) |
| Giro 0.9, distancia 4 | 91 ms (11 FPS) | 25 ms (40 FPS) |

Tras un rato de uso, con el equipo caliente, los tiempos suben hasta un 60 %.

## Usar el prototipo

Es la misma escena dentro de VS Code, sin compilar nada.

1. Instalar en VS Code la extensión *Shader Toy* (`stevensona.shader-toy`).
2. Abrir en VS Code la carpeta `VisorKerr` o `generales_Opus`; si no, la extensión no puede leer la imagen.
3. Abrir `shaders/prototipo.glsl` y ejecutar **Shader Toy: Show GLSL Preview** (Ctrl+Shift+P).

Al arrastrar con el mouse la cámara da vueltas alrededor del agujero. Los deslizadores son:

| Nombre | Qué cambia |
|---|---|
| `giro` | Giro `a`, de 0 a 1,3 |
| `carga` | Carga `Q`. Con carga, las órbitas del disco son aproximadas |
| `distancia` | Distancia de la cámara, en masas |
| `calidad` | Tamaño relativo del paso `h0`: 0,2 normal, 0,1 alta |
| `disco_opacidad` | 0 quita el disco |
| `disco_exterior` | Radio del borde exterior. El interior es la última órbita estable |
| `disco_interior_desnuda` | Borde interior cuando no hay horizonte, donde esa órbita no se calcula |
| `disco_temperatura` | La máxima, en kelvin. Es ilustrativa |
| `modo` | 0 normal, 1 número de pasos, 2 error de `H`, 3 cuadrícula cada 15° |

En los modos 1 y 2, azul es poco y rojo mucho (en el 2, 1e-3 o más), magenta es un rayo que se quedó
sin pasos y blanco uno que chocó con el anillo. En el modo 2 la sombra es negra.

**Singularidad desnuda.** Si `a² + Q² > 1` no hay horizonte, y la luz puede pasar por dentro del
anillo a otra región (`r < 0`), que usa `andromeda.jpg`. Para verla: `giro` 1.183, `distancia` 8,
`disco_opacidad` 0 y la cámara casi sobre el polo. Es un círculo en el centro; con `modo` 3 sale en
negativo.

Si va lento, reducir el panel de la vista previa: el costo es proporcional a los píxeles. La singularidad
desnuda es lo más caro.

## Comprobar la física

```bash
./build/visor_kerr --prueba          # el borde de la sombra, con el shader real
python3 pruebas/sombra.py            # lo mismo en Python; necesita NumPy
python3 pruebas/sombra.py --h0 0.1
python3 pruebas/anillo_y_disco.py
```

Las de Python repiten, con números de 32 bits, las cuentas de los shaders. `sombra.py` compara el borde de
la sombra con la teoría. `anillo_y_disco.py` comprueba las órbitas del disco y que, al cruzar el
anillo, se conserve la constante de Carter, que el integrador no conoce.

Con giro mayor que 1 y la cámara cerca del plano, el error de `H` en el shader pasa de 1e-3 en el 9 %
de los rayos de prueba, los que rozan el anillo. Desde el polo casi ninguno pasa.

El gradiente de la métrica se calcula con su fórmula exacta y no con diferencias finitas: es más
preciso y bajó el tiempo por cuadro a menos de la mitad.

## Archivos

| Archivo | Contenido |
|---|---|
| `shaders/kerr.glsl` | Métrica, cámara e integrador. No depende de quién lo use |
| `shaders/disco.glsl` | Órbitas, corrimiento de la luz y color del disco. Incluye `kerr.glsl` |
| `shaders/escena.glsl` | Del rayo al color: cielo, disco y modos de depuración. Lo comparten las dos entradas |
| `shaders/prototipo.glsl` | Entrada para la extensión |
| `shaders/visor.frag` | Entrada para el programa |
| `src/main.cpp` | Opciones y bucle principal |
| `src/Trazador` | Dibuja la escena en una textura |
| `src/Shader` | Compila los shaders, resuelve `#include` y traduce los errores a archivo y línea |
| `src/Panel` | La interfaz |
| `src/Exportador`, `Recorrido` | Imágenes grandes y video; puntos de cámara y su interpolación |
| `src/Camara`, `Ventana`, `Imagen`, `Parametros` | Cámara libre; teclado y mouse; texturas y PNG; valores ajustables |
| `src/Prueba`, `pruebas/sombra.frag` | La prueba numérica del programa |
| `pruebas/kerr_numpy.py` | Las cuentas de los shaders en NumPy: si cambian ellos, debe cambiar |
| `pruebas/sombra.py`, `anillo_y_disco.py` | Pruebas numéricas |
| `assets/` | Panoramas del cielo |

## Referencias

- Mykhailo Moroz, [*Visualizing General Relativity*](https://michaelmoroz.github.io/TracingGeodesics/):
  trazado con el hamiltoniano.
- Bardeen, Press y Teukolsky (1972), *Rotating Black Holes*: última órbita estable y órbitas circulares.
- James, von Tunzelmann, Franklin y Thorne, [*Visualizing Interstellar's Wormhole*](https://arxiv.org/abs/1502.03809).

Bibliotecas: [Dear ImGui](https://github.com/ocornut/imgui) (MIT), [stb](https://github.com/nothings/stb)
(MIT o dominio público), [GLFW](https://www.glfw.org) (zlib) y [libepoxy](https://github.com/anholt/libepoxy) (MIT).

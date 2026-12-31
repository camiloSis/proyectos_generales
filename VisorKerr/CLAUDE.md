# VisorKerr: visor de agujeros negros

Programa de escritorio que dibuja en tiempo real un agujero negro de Kerr-Newman (con giro y carga) trazando geodésicas de luz en la GPU, con cámara libre y panel de controles. Referencia visual: el editor de SpaceEngine.

No modifiques nada fuera de `VisorKerr/`.

## Alcance

Las etapas 1 a 4 están terminadas. La etapa 5 son los planes de `docs/PLANES_FUTUROS.md`: uno a la vez, y solo cuando Camile lo decida. Sigue la guía de ese archivo y, al terminar uno, pásalo a "Terminados". No agregues código "por si acaso" para los demás. Si surge una idea nueva, anótala ahí.

## Forma de trabajo

- Responde en español. Comentarios e interfaz en español; identificadores en español sin tildes.
- Al terminar cada etapa, **detente**: explica qué se hizo, cómo probarlo y qué conviene revisar. Camile quiere probar y leer el código antes de seguir.
- Camile estudia Ingeniería de Sistemas y conoce C++ (clases, plantillas, memoria dinámica), pero no des por sabido OpenGL ni relatividad. Comenta el porqué, no lo obvio.
- No ejecutes `sudo`: muestra el comando y espera.
- No hagas commits: los hace Camile.
- No digas que algo se ve bien sin haber mirado una captura. Si no pudiste comprobar algo, dilo.

## Entorno

Fedora 44, KDE Plasma, VS Code con la extensión Shader Toy (stevensona).

```bash
sudo dnf install gcc-c++ cmake glfw-devel libepoxy-devel mesa-libGL-devel
```

- C++20, CMake, OpenGL 3.3 core, GLFW, libepoxy para cargar OpenGL.
- Dear ImGui v1.93.1 (backends GLFW y OpenGL3) y `stb_image` / `stb_image_write`, con `FetchContent` y versión fija.
- Incluye `<epoxy/gl.h>` antes que GLFW y define `GLFW_INCLUDE_NONE`.
- No agregues otras dependencias sin preguntar.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j   # sin advertencias
./build/visor_kerr            # --ayuda lista las opciones
```

## Estructura

```
VisorKerr/
  shaders/
    kerr.glsl          núcleo: métrica, cámara, integrador
    disco.glsl         disco de acreción; incluye kerr.glsl
    escena.glsl        del rayo al color: cielo, disco, depuración; incluye disco.glsl
    prototipo.glsl     entrada para Shader Toy
    visor.frag         entrada para el programa
  src/
    main               opciones y bucle principal
    Trazador, Shader   dibujo en una textura; compilación, #include y errores con archivo y línea
    Camara, Ventana    cámara libre; teclado y mouse
    Panel              interfaz con ImGui
    Exportador         imágenes por mosaicos y con varias muestras; video con ffmpeg
    Recorrido          puntos de cámara e interpolación
    Parametros         valores ajustables, límites y archivos clave=valor
    Imagen, Prueba     texturas y PNG; prueba numérica del programa
  pruebas/             sombra.frag (--prueba), kerr_numpy.py, sombra.py, anillo_y_disco.py
  assets/              vialactea.jpg, andromeda.jpg
  docs/                PLANES_FUTUROS.md
```

La física vive **solo** en `kerr.glsl` y `disco.glsl`. Las dos entradas incluyen solo `escena.glsl`, para dar la misma imagen. Los archivos compartidos no declaran uniforms ni leen texturas: reciben los parámetros como argumentos o en un `struct`.

La extensión compila además cada archivo incluido por separado y con reglas antiguas de GLSL. Por eso, en los compartidos: cada uno incluye lo que necesita, los bucles tienen tope constante, los arreglos se indexan con el contador de un bucle y no se devuelven estructuras con arreglos.

Un parámetro nuevo se agrega en `Parametros.h` y en la tabla de `Parametros.cpp`; de ahí salen la línea de comandos, los archivos y los límites del panel. Si va al shader, su nombre es el del uniform, y falta declararlo en `visor.frag` y en `prototipo.glsl`. `Mezcla` dice cómo cambia dentro de un recorrido.

Si falta una imagen, el programa usa una cuadrícula generada en el shader, que además sirve para ver la distorsión.

## Física

Unidades G = c = 1 y M = 1. Firma (−+++). Coordenadas de Kerr-Schild; `x = (t, x, y, z)` y el giro apunta a +z. `a` es el giro y `Q` la carga.

```
rho2 = x² + y² + z² − a²
r²   = ½ (rho2 + sqrt(rho2² + 4 a² z²))
k    = ( (r x + a y)/(r²+a²), (r y − a x)/(r²+a²), z/r )      |k| = 1
f    = r² (2 M r − Q²) / (r⁴ + a² z²)
g_μν = η_μν + f K_μ K_ν        con K = (1, k)
```

**Inversa exacta.** No uses `inverse(mat4)`: `g^μν = η^μν − f L^μ L^ν`, con `L = (−1, k)`.

**Hamiltoniano**, con `s = −p_t + k·p`:

```
H      = ½ (−p_t² + |p|² − f s²)          vale 0 para la luz
dx/dλ  = p − f s k
dp/dλ  = ½ ∇(f s²)       (p constante al derivar)
p_t    = constante, porque la métrica no depende de t
```

El gradiente es **exacto**, derivado a mano solo de `f s²` (`derivar` en `kerr.glsl`). Reemplazó a las diferencias centradas: es más preciso, sobre todo cerca del anillo, y bajó el tiempo por cuadro a menos de la mitad. Con `c = k_z = cos θ` y `Σ = r² + a² c²`:

```
f   = (2r − Q²) / Σ
∇r  = (r x + a² c ẑ) / Σ
∇c  = (−c x, −c y, r (1 − c²)) / Σ       sin dividir entre r, que es 0 al cruzar el anillo
```

**Rayo inicial.** Observador euleriano, válido también dentro de la ergosfera. Requiere `f > −1`. Para una dirección de vista unitaria `d`:

```
w = sqrt(1 + f)
u = ( w, −f k / w )
n = d − (1 − 1/w) k (k·d)
v = (0, n) − u            tangente nula hacia el pasado
p = g v
```

El trazado va **hacia el pasado**, desde la cámara. No reemplaces `v` por `(1, d)`: no es nulo en espacio curvo. Tampoco normalices `p`, porque rompe el corrimiento al rojo.

**Integrador: RK4.** El Euler del artículo de referencia no sirve aquí: con el mismo paso erró el tamaño de la sombra en ~4 % para a = 0 y dejó de detectar capturas con a = 0.9.

```
r₊ = 1 + sqrt(1 − a² − Q²)          (0 si a² + Q² > 1)
h  = h0 · max(r − 0.9 r₊, 0.05) / |dx/dλ|       h0 = 0.2 normal, 0.1 alta calidad
```

- **Capturado:** `r` menor que el de la órbita circular de la luz más interna (raíz de `r² − 3r + 2Q² + 2a √(r − Q²)`) y yendo hacia dentro: ya no puede volver. También `r < 1.01 r₊`. Vale con la cámara fuera del horizonte. Con solo el segundo corte, algún rayo junto al polo rebotaba y dejaba puntos claros en la sombra.
- **Escapa:** `r` mayor que el límite (al menos 40 y mayor que la distancia de la cámara) y alejándose. Su dirección final es `+dx/dλ`: el parámetro ya avanza hacia el pasado.
- **Sin pasos:** píntalo negro y, en modo depuración, magenta.

El tope es de 700 pasos con h0 = 0.2; crece con `0.2 / h0` y es el triple sin horizonte (`topeDePasos`).

**Giro mayor que 1 (singularidad desnuda).** No hay horizonte. Los rayos que cruzan el disco interior del anillo (`z = 0`, `x² + y² < a²`) pasan a la región `r < 0`. El signo de `r` va en `Rayo.lado` y cambia al cruzar ese disco; al otro lado se ve `andromeda.jpg`. El paso es `h0 · d · min(Δ / (r² + a²), 1) / |dx/dλ|`, con `d` la distancia al anillo y `Δ = r² − 2r + a² + Q²`, y el rayo se corta con `d < 0.001`. El cruce está validado: con 64 bits y pasos cortos H tiende a 0 y se conserva la constante de Carter. En el shader, con la cámara cerca del plano, H pasa de 1e-3 en el 9 % de los rayos de prueba, los que rozan el anillo.

**Disco.** Va del ISCO al radio exterior; sin horizonte, el interior es manual. `g = (p·u_camara)/(p·u_disco)` con `Ω = 1/(r^1.5 + a)`, exacta solo con Q = 0. `L_z` se toma donde el rayo sale de la cámara: junto al horizonte `p` crece y se pierden sus cifras.

**Cámara.** No baja de `r = 1.1 r₊`, ni de 0.5 sin horizonte.

## Etapas

1. Prototipo en GLSL (lista)
2. Disco, singularidad desnuda y modos de depuración (lista)
3. Programa propio: ventana, cámara libre, F5, escala interna y `--captura` (lista)
4. Interfaz con Dear ImGui (lista)
5. Planes de `docs/PLANES_FUTUROS.md`
   1. Exportar imágenes grandes y video (listo)
   2. a 7. Pendientes

## Prueba numérica obligatoria

Cada vez que cambie `kerr.glsl` o `disco.glsl`, repite el cambio en `pruebas/kerr_numpy.py` y ejecuta:

```bash
./build/visor_kerr --prueba          # borde de la sombra, con el shader real
python3 pruebas/sombra.py            # lo mismo en NumPy, float32
python3 pruebas/anillo_y_disco.py    # gradiente, disco, radio sin retorno y cruce del anillo
```

La prueba compara el borde de la sombra con la teoría. En el plano ecuatorial, `b = L_z/E` con `L_z = x p_y − y p_x` y `E = −p_t`. Los rayos capturados cumplen `b₋ < b < b₊`:

| a | b₋ | b₊ |
|---|---|---|
| 0 | −5.196 | 5.196 |
| 0.6 | −6.316 | 3.838 |
| 0.9 | −6.832 | 2.844 |

Fórmulas (Q = 0): `b₊ = 6 cos(acos(−a)/3) − a` y `b₋ = −(6 cos(acos(a)/3) + a)`.

Tolerancia: 0.5 % más el ancho del muestreo. Además, H debe quedar por debajo de 1e-3 en los rayos que escapan.

## Rendimiento

Objetivo: 60 FPS a 1280×720 con a = 0.9 y h0 = 0.2. Si no se llega, reduce la escala interna antes que la precisión. Mide antes de optimizar (`--medir N`) e informa los FPS y la GPU con la que se midió.

En Intel RPL-P con esa escena: 42 ms a escala 1 y 12 ms a 0.5, que es la inicial. Con el equipo caliente sube hasta un 60 %: para comparar dos versiones, mídelas alternadas. Lo más lento es la singularidad desnuda y la cámara muy cerca. Ya se probó sin ganancia: reutilizar el campo del punto y reducir registros para que compile en SIMD16.

## Referencias y licencias

- Método: Mykhailo Moroz, *Visualizing General Relativity*, https://michaelmoroz.github.io/TracingGeodesics/
- Agujeros de gusano en *Interstellar*: https://arxiv.org/abs/1502.03809

Escribe el código a partir de las fórmulas de arriba. El README cita estas fuentes. No copies shaders de Shadertoy: muchos tienen licencia no comercial o ninguna indicada.

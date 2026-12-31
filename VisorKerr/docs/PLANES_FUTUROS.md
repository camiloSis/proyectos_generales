# Planes futuros y guía de desarrollo

Etapa 5 de VisorKerr. Nada de esto se implementa hasta terminar las etapas 1 a 4 y decidirlo explícitamente.

## Orden sugerido

| # | Plan | Dificultad | Depende de |
|---|---|---|---|
| 1 | Exportar imágenes grandes y video (terminado) | Baja | Captura de la etapa 3 |
| 2 | Estrellas como puntos | Media | Etapa 3 |
| 3 | Otras métricas | Media | `kerr.glsl` |
| 4 | Disco volumétrico | Alta | Disco de la etapa 2 |
| 5 | Planetas y objetos | Alta | Plan 3 |
| 6 | Caída dentro del horizonte | Alta | Etapa 3 |
| 7 | Versión web | Media | Etapa 4 |

## 2. Estrellas como puntos

Una foto de fondo se ve borrosa al ampliarse cerca de la sombra. Las estrellas individuales se mantienen nítidas.

- Generarlas por celdas según la dirección final del rayo, o usar un catálogo real (por ejemplo, el Hipparcos).
- Ajustar su brillo según cuánto amplía el agujero esa zona del cielo.
- Riesgo: parpadeo al mover la cámara. Se reduce dando a cada estrella un tamaño mínimo en píxeles.

**Listo cuando:** las estrellas forman arcos nítidos junto a la sombra y no parpadean.

## 3. Otras métricas

- **Agujero de gusano:** ya existe un prototipo (`agujero_largo.glsl`), con garganta y suavidad ajustables. Al ser simétrico, basta con seguir el rayo en un plano.
- **Motor warp de Alcubierre:** no tiene la forma de Kerr-Schild, así que necesita su propia inversa. Además depende del tiempo: `p_t` deja de ser constante y hace falta una cuarta derivada.

Guía: definir una interfaz común (métrica, inversa, criterio de fin) y elegirla al compilar el shader con `#define`. Un `if` por paso sería más lento.

Cada métrica nueva necesita su propia prueba numérica con un resultado conocido.

**Listo cuando:** se cambia de métrica desde el panel y Kerr conserva su resultado y su velocidad.

## 4. Disco de acreción volumétrico

- Dar grosor al disco y acumular luz y opacidad a lo largo del rayo.
- Usar subpasos de tamaño uniforme dentro del volumen, aparte del paso de la geodésica. Si no, aparecen bandas.
- Turbulencia con ruido 3D que rota con la velocidad orbital de cada radio. Reiniciar el ruido por ciclos, porque el giro diferencial lo estira sin límite.
- Ruido azul en el inicio de cada subpaso para disimular los cortes.

**Listo cuando:** se ve gas con volumen desde el borde del disco, sin bandas, a 30 FPS o más.

## 5. Planetas y objetos

- Empezar con esferas: función de distancia (SDF) y paso igual al mínimo entre el de la geodésica y la distancia al objeto.
- Luego texturas, iluminación y varios planetas.
- Los objetos en movimiento son más difíciles: la luz tarda en llegar, así que hay que evaluar su posición en el tiempo en que salió cada rayo. Limitarse a órbitas con fórmula conocida.
- Modelos de triángulos: fuera de alcance por ahora.

**Listo cuando:** un planeta detrás del agujero se ve deformado en un anillo.

## 6. Caída dentro del horizonte

- El criterio de captura actual supone que la cámara está fuera. Dentro hay que replantearlo.
- El observador euleriano sigue siendo válido si `f > −1`, pero no equivale a alguien en caída libre. Hay que agregar su velocidad.
- Cerca de la singularidad la precisión de 32 bits no alcanza: detener la cámara antes.

**Listo cuando:** se cruza el horizonte sin saltos en la imagen.

## 7. Versión web

- WebGL2 usa GLSL ES 3.00, muy cercano al actual: `kerr.glsl` debería servir con cambios mínimos.
- Three.js, o WebGL directo, y un panel sencillo en HTML.
- Bajar la calidad por defecto en celulares.

**Listo cuando:** abre desde un enlace y funciona en un navegador de PC y en uno de celular.

## Guía para agregar cualquier función

1. Escribir aquí qué se quiere lograr y cómo se sabrá que está listo.
2. Probar primero en `prototipo.glsl`, si es un efecto visual.
3. Mantener la física en los shaders compartidos y la interfaz en `src/`.
4. Ejecutar la prueba numérica de la sombra si cambió `kerr.glsl`.
5. Medir los FPS antes y después, con la misma escena.
6. Guardar capturas de comparación.
7. Actualizar el README y pasar el plan a "Terminados".

## Errores comunes

| Síntoma | Causa probable |
|---|---|
| Puntos negros o de colores sueltos | NaN: división entre `r` cercano a 0 |
| Anillos con ruido lejos del centro | `eps` muy pequeño para float de 32 bits |
| Sombra de tamaño incorrecto | Paso `h0` muy grande, o Euler en vez de RK4 |
| Línea vertical en el cielo | Costura del panorama: usar `textureLod` con nivel 0 |
| Imagen congelada o reinicio del controlador | Demasiados pasos por cuadro: bajar la escala |

## Ideas sueltas

- **Decidir la captura por adelantado.** Con `E`, `L_z` y la constante de Carter se sabe, antes de trazar, si un rayo acabará cayendo. Esos rayos podrían cortarse al pasar el borde interior del disco. Hoy, con giro 0.998, casi toda la sombra gasta los 700 pasos (sale negra, que es lo correcto).
- **Escala interna automática:** bajarla al moverse y subirla al quedarse quieto.

## Terminados

### 1. Exportar imágenes y video

`src/Exportador` y `src/Recorrido`.

- Mosaicos de 512 píxeles y de 1 a 64 muestras por píxel, promediadas en luz lineal.
- Recorridos con puntos que guardan todos los parámetros, unidos por una cúbica monótona: no se pasa de los valores de los puntos.
- Cuadros numerados con paso de tiempo fijo, unidos con `ffmpeg` (H.264).

Comprobado: en una imagen de 7680 × 4320, la diferencia entre píxeles vecinos en las uniones es la misma que a su alrededor (entre 0.96 y 1.09 veces). Por mosaicos o de una vez sale lo mismo, con diferencia máxima de 1 nivel de 255. Un video de 10 s a 30 FPS tiene 300 cuadros, y la velocidad de la cámara no da saltos.

Al ver la imagen 8K aparecieron puntos claros en la sombra, junto al polo: un error del integrador. Se corrigió con el radio sin retorno, descrito en `CLAUDE.md`.
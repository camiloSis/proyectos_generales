# Planes futuros y guía de desarrollo

Etapa 5 de VisorKerr. Nada de esto se implementa hasta terminar las etapas 1 a 4 y decidirlo explícitamente.

## Orden sugerido

| # | Plan | Dificultad | Depende de |
|---|---|---|---|
| 1 | Exportar imágenes grandes y video | Baja | Captura de la etapa 3 |
| 2 | Estrellas como puntos | Media | Etapa 3 |
| 3 | Otras métricas | Media | `kerr.glsl` |
| 4 | Disco volumétrico | Alta | Disco de la etapa 2 |
| 5 | Planetas y objetos | Alta | Plan 3 |
| 6 | Caída dentro del horizonte | Alta | Etapa 3 |
| 7 | Versión web | Media | Etapa 4 |

## 1. Exportar imágenes y video

- Imágenes más grandes que la pantalla: dibujar por mosaicos y unirlos, para que la GPU no se bloquee con un cuadro muy pesado.
- Varias muestras por píxel para suavizar los bordes.
- Video: guardar cuadros numerados con paso de tiempo fijo y unirlos con `ffmpeg`.
- Recorridos de cámara: guardar puntos clave e interpolarlos con una curva suave.

**Listo cuando:** se exporta una imagen 8K sin uniones visibles y un video de 10 s con movimiento parejo.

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

(agregar aquí)

## Terminados

(agregar aquí)
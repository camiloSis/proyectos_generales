# L4D2 ModsVersus Fedora Linux

Mods del Workshop en un solo `pak01_dir.vpk` cargado mediante `gameinfo.txt`.

> Última actualización: 2026-12-10

---

## Índice

1. [De qué se trata](#1-de-qué-se-trata)
2. [Entorno](#2-entorno)
3. [Conceptos clave](#3-conceptos-clave)
4. [Estado actual](#4-estado-actual)
5. [Paso a paso en Fedora](#5-PROCEDIMIENTO)
6. [Ajustes visuales: brillo y vistas de infectado](#6-ajustes-visuales-brillo-y-vistas-de-infectado)
7. [Historial: aciertos y fallos](#7-historial-aciertos-y-fallos)
8. [Consideraciones y advertencias](#8-consideraciones-y-advertencias)
9. [Mantenimiento: qué hacer tras verificar archivos o actualizar](#9-mantenimiento-qué-hacer-tras-verificar-archivos-o-actualizar)
10. [Solución de problemas](#10-solución-de-problemas)
11. [Respaldos y archivos de prueba](#11-respaldos-y-archivos-de-prueba)
12. [Sugerencias futuras](#12-sugerencias-futuras)
13. [Fuentes](#13-fuentes)

---

## 1. De qué se trata

Windows:

1. Extraer los `.vpk` de los mods del Workshop.
2. Fusionar su contenido en una carpeta `pak01_dir`.
3. Empaquetarla como `pak01_dir.vpk`.
4. Ponerla en una carpeta propia en la raíz del juego (aquí: `modsversus/`).
5. Añadir esa carpeta como primera entrada de `SearchPaths` en `left4dead2/gameinfo.txt`.

Así el motor carga el contenido como si fuera parte del juego base.

Este documento adapta ese procedimiento: VAC con Proton, brillo en
Wayland, etc.

---

## 2. Entorno

| Elemento | Valor |
|---|---|
| Sistema | Fedora Linux 44, KDE Plasma en **Wayland** |
| Pantalla | 1920×1200 (16:10), panel interno `eDP-1` |
| Steam | Paquete **RPM** (`steam-1.0.0.87-1.fc44`). No hay Flatpak |
| Biblioteca Steam | Una sola: `~/.local/share/Steam` |
| Juego | `~/.local/share/Steam/steamapps/common/Left 4 Dead 2` |
| Versión de L4D2 | **Nativa de Linux** (compatibilidad: *Default / Steam Linux Runtime*) |
| Renderizador | **Vulkan** (`-vulkan`, DXVK nativo incluido en el juego) |
| Opciones de lanzamiento | `-console -novid -vulkan` |
| Herramienta VPK | `vpk` de Python 1.4.0 (`pip install --user vpk`) |
| Alternativa | `bin/vpk.exe` con Wine (confirmado que funciona) |

---

## 3. Conceptos clave

### Archivos del juego
| Tipo | Qué es | ¿Necesita Proton? |
|---|---|---|
| `.exe` | Programa de Windows | Sí, es lo que lanza Proton |
| `.dll` | Librería de Windows que carga el `.exe` | Sí, de forma indirecta |
| `hl2_linux`, `.so` | Equivalentes nativos de Linux | No |
| `.vpk` | Paquete de datos de Valve (texturas, modelos, sonidos, scripts) | No, es igual en Windows y Linux |
| `.cfg`, `.txt`, `.bsp`… | Configuración y mapas | No |

- Los **`.vpk` son independientes del sistema**. Cambiar entre versión Windows y
  nativa no los toca, y los mods sirven en ambas.
- Al pasar de Proton a la versión nativa, Steam **agregó** los binarios de Linux
  **sin borrar** los `.exe` ni los `.dll`. Ambos conviven en la carpeta.

### Proton vs versión nativa
- **Proton** ejecuta la versión Windows con una capa de compatibilidad (Wine + DXVK).
  Se configura en *Propiedades → Compatibilidad*. Cualquier opción "Proton X"
  descarga y usa la versión Windows.
- **Default / Steam Linux Runtime / Legacy runtime** usa la versión **nativa**.
- **Con Proton, L4D2 no entra a servidores VAC** (ver [§7](#7-historial-aciertos-y-fallos)).
  Para jugar online hay que usar la versión **nativa**.

### Formato VPK
- L4D2 usa **VPK versión 1**. Firma `0x55AA1234`, encabezado de 12 bytes.
- Todos los mods del Workshop instalados son v1, y todas sus rutas internas están en minúsculas.

---

## 4. Estado actual

**Funciona:** se entra a Versus online, los mods de `modsversus/` se cargan y el
brillo se puede ajustar.

| Componente | Estado |
|---|---|
| Versión del juego | Nativa de Linux, con `-vulkan` |
| `left4dead2/gameinfo.txt` | Contiene `Game modsversus` como **primera** línea de `SearchPaths` |
| `modsversus/pak01_dir.vpk` | Activo (copia de `modsversus_consolidado.vpk`, 756 MB, 3976 archivos, v1) |
| `modsversus/modsversus_consolidado.vpk` | Original de julio, **no lo carga el juego** (nombre incorrecto). Se puede borrar para liberar 756 MB |
| Vistas de infectado (`ghost*`, `infected*`) | **Quitadas**: movidas a `~/vpk-test/respaldo_correction/` |
| Brillo | Funciona con `-vulkan`. `autoexec.cfg` pone `mat_monitorgamma 1.6` |
| `video.txt` | Normal (escribible), **sin** la línea del stencil |
| `addonlist.txt` | Limpio, sin la entrada de prueba `prueba_fusion.vpk` |
| `addons/workshop/modsversus_consolidado/` | Carpeta de archivos sueltos de un intento anterior. El juego no la usa; se puede borrar |

Contenido de `modsversus/pak01_dir.vpk`:

| Carpeta | Archivos |
|---|---|
| `materials` | 3658 |
| `models` | 213 |
| `sound` | 66 |
| `particles` | 10 |
| `resource` | 7 |
| `scripts` | 4 |
| Sueltos en la raíz (capturas `.jpg`, `addoninfo.txt`, `preview.png`, `license.txt`…) | 21, innecesarios |

---

## 5. PROCEDIMIENTO

### Equivalencias con la guía de Windows
| Windows | Fedora |
|---|---|
| Instalar *L4D2 Authoring Tools* | **No hace falta**: usar `vpk` de Python |
| Arrastrar un `.vpk` sobre `vpk.exe` | `vpk -x carpeta_salida mod.vpk` |
| Arrastrar `pak01_dir` sobre `vpk.exe` | `vpk -c pak01_dir -cv 1 pak01_dir.vpk` |
| Explorador / Bloc de notas | Dolphin (`Ctrl+H` muestra ocultos) / Kate |
| Atributo "Solo lectura" | `chmod a-w`. **No es suficiente** en Linux: usar `sudo chattr +i` |

### 0. Requisitos (una sola vez)
```bash
pip install --user vpk     # instala el comando "vpk" en ~/.local/bin
vpk --version
```
En Steam: L4D2 → *Propiedades → Compatibilidad* → **Default (Steam Linux Runtime)**, no Proton.
Opciones de lanzamiento: `-console -novid -vulkan`.

### 1. Variables de trabajo
```bash
JUEGO="$HOME/.local/share/Steam/steamapps/common/Left 4 Dead 2"
WS="$JUEGO/left4dead2/addons/workshop"
TRABAJO="$HOME/vpk-trabajo"        # fuera de la carpeta del juego
mkdir -p "$TRABAJO"/{orig,ext,pak01_dir}
```

### 2. Identificar los mods
Cada mod del Workshop es `<número>.vpk`, con su portada `<número>.jpg` al lado.
```bash
vpk -p -f addoninfo.txt "$WS/121146769.vpk"   # muestra el nombre y la descripción del mod
vpk -l "$WS/121146769.vpk"                    # lista su contenido
```

### 3. Copiar y extraer
Trabaja siempre con **copias**, nunca dentro de `workshop/`.
```bash
cp "$WS"/121146769.vpk "$WS"/121143072.vpk "$TRABAJO/orig/"
cd "$TRABAJO"
for f in orig/*.vpk; do vpk -x "ext/$(basename "$f" .vpk)" "$f"; done
```

### 4. Revisar conflictos antes de fusionar
Si dos mods traen el mismo archivo, **solo queda el último que copies**.
```bash
cd "$TRABAJO/ext"
find . -type f | cut -d/ -f3- | sort | uniq -d     # rutas repetidas entre mods
```

### 5. Fusionar en `pak01_dir`
```bash
cd "$TRABAJO"
for d in ext/*/; do cp -r "$d". pak01_dir/; done   # en conflicto gana el último
# Quitar lo que no sirve dentro del paquete:
rm -f pak01_dir/addoninfo.txt pak01_dir/addonimage.jpg pak01_dir/*.jpg pak01_dir/*.png
```
- Nombre de carpeta **en minúsculas**: `pak01_dir` (es *pak*, no *pack*).
- Mantén todas las rutas en minúsculas: Linux distingue mayúsculas.

### 6. Empaquetar (¡con `-cv 1`!)
```bash
vpk -c pak01_dir -cv 1 pak01_dir.vpk
vpk pak01_dir.vpk | head -3        # debe decir "Version: 1"
vpk -t pak01_dir.vpk && echo OK    # verificación
```
> ⚠️ Sin `-cv 1`, la herramienta de Python crea **VPK v2** (su valor por defecto),
> que no es el formato de L4D2.

### 7. Instalar en la carpeta de mods
```bash
mkdir -p "$JUEGO/modsversus"
cp pak01_dir.vpk "$JUEGO/modsversus/pak01_dir.vpk"
```
El archivo **debe llamarse exactamente `pak01_dir.vpk`**: el motor solo monta ese
nombre en cada carpeta de `SearchPaths`.

### 8. `gameinfo.txt`
En `left4dead2/gameinfo.txt`, sección `SearchPaths`, la primera línea debe ser:
```
			Game				modsversus
```
Formato: 3 tabulaciones + `Game` + 4 tabulaciones + nombre. El archivo usa finales de
línea **CRLF**. Para agregarla sin romper el formato:
```bash
G="$JUEGO/left4dead2/gameinfo.txt"
cp -p "$G" "$G.bak"
grep -qP '^\t+Game\t+modsversus' "$G" || \
  sed -i '/SearchPaths/,/}/ s/^\(\t\t\tGame\t\t\t\tupdate\r\?\)$/\t\t\tGame\t\t\t\tmodsversus\r\n\1/' "$G"
awk '/SearchPaths/,/}/' "$G"
```

### 9. Probar
1. Desactiva en *Add-ons* los mods originales que van dentro del VPK fusionado.
2. Entra a Versus online y comprueba que se ven los cambios.

---

## 6. Ajustes visuales: brillo y vistas de infectado

### Brillo: solucionado con `-vulkan`
- **Problema:** con la versión nativa en OpenGL (`libtogl.so`), el juego cambia el
  brillo modificando la gamma de la pantalla, y **Wayland no lo permite**. El
  control de brillo no hacía nada.
- **Solución:** opción de lanzamiento **`-vulkan`**. El juego usa entonces DXVK
  (`bin/libdxvk_d3d9.so`), que aplica el brillo dentro de la imagen.
- El brillo **solo se ajusta en pantalla completa**, no en ventana sin bordes.
- `mat_monitorgamma`: **más bajo = más claro** (rango 1.6–2.6). `autoexec.cfg` usa `1.6`.
- Al activar `-vulkan` se reinician las opciones de video: revisa la resolución
  (1920×1200) y la pantalla completa.

### Arreglo del stencil en `video.txt`: no funcionó
- Línea probada: `"setting.mat_tonemapping_occlusion_use_stencil"		"1"`.
- Con `chmod a-w`, **el juego reemplazó el archivo** al cerrarse y la línea desapareció.
- Ya no hace falta gracias a `-vulkan`. Si algún día se quiere volver a probar, el
  bloqueo real en Linux es `sudo chattr +i video.txt` (y `sudo chattr -i` para quitarlo).
  Mientras esté bloqueado, ningún cambio de video del juego se guarda.

### Vistas de infectado (pantallas gris y marrón)
Son **4 archivos** (no 2) en `left4dead2/materials/correction/`:
```
ghost.raw  ghost.pwl.raw  infected.raw  infected.pwl.raw
```
Estado: **movidos** a `~/vpk-test/respaldo_correction/`. Para restaurarlos:
```bash
cp ~/vpk-test/respaldo_correction/* "$JUEGO/left4dead2/materials/correction/"
```

### Resolución
Se mantiene la nativa, **1920×1200**. `autoexec.cfg` la fuerza en cada arranque
(`mat_setvideomode 1920 1200 1` / `0`). Para cambiarla hay que editar también esas líneas.

---

## 7. Historial: aciertos y fallos

| # | Prueba / acción | Resultado |
|---|---|---|
| 1 | Buscar herramienta nativa `vpk_linux32` | ❌ No existe. Solo `bin/vpk.exe` (PE32 de Windows) |
| 2 | `vpk.exe` con Wine | ✅ Funciona (confirmado por el usuario) |
| 3 | `vpk` de Python: flags `-x` y `-c` | ✅ Correctos. ⚠️ Crea **v2 por defecto**, hay que usar `-cv 1` |
| 4 | Ida y vuelta: 2 mods → extraer → fusionar → empaquetar → extraer | ✅ 8/8 archivos idénticos byte a byte (SHA-256); encabezado v1 correcto |
| 5 | Mayúsculas en rutas de los 45 VPK del Workshop | ✅ 0 rutas con mayúsculas |
| 6 | VPK de prueba en `addons/`: ¿lo registra el juego? | ✅ Aparece en `addonlist.txt` como activado |
| 7 | Comprobar el montaje con `path` (en el menú y en un mapa) | ❌ No concluyente: en L4D2 `path` **no lista ningún VPK** |
| 8 | Comprobar con `+exec` de un `.cfg` dentro del VPK | ❌ No concluyente: los comandos `+` se ejecutan antes de montar los addons |
| 9 | Revisar la configuración de julio | 🔎 Ya existían `modsversus/` y la línea en `gameinfo.txt`, pero el VPK se llamaba `modsversus_consolidado.vpk`, **un nombre que el motor ignora** |
| 10 | Copiar como `modsversus/pak01_dir.vpk` | ✅ Los mods cargan |
| 11 | Versus online con Proton 10.0-4 | ❌ *"Please remove plug-ins before attempting to connect to a VAC secure server"* |
| 12 | Reiniciar Steam | ❌ Sigue el error |
| 13 | Verificar la integridad del juego | 🔎 Restauró `gameinfo.txt` (quitó `modsversus`), 4 archivos de `correction` y `modelsounds.cache`. ❌ Siguió el error |
| 14 | Pasar a la **versión nativa** de Linux | ✅ **Entra a Versus online.** La causa era Proton |
| 15 | Volver a poner `Game modsversus` en `gameinfo.txt` | ✅ Mods funcionando online |
| 16 | Arreglo del stencil + solo lectura | ❌ El juego reemplazó el archivo; sin efecto |
| 17 | `-vulkan` | ✅ **El brillo funciona** |

---

## 8. Consideraciones y advertencias

- **Proton y VAC:** con Proton aparece el error de plug-ins y no se puede entrar a
  servidores VAC. Usa siempre la versión nativa para jugar online.
- **`-insecure`:** solo para pruebas locales. Con él no se puede entrar a servidores
  VAC. No dejarlo en las opciones de lanzamiento.
- **Modificar `.exe` o `.dll`:** riesgo de **ban de VAC**. Este proyecto solo toca
  contenido (`.vpk`), configuración y `gameinfo.txt`.
- **`sv_consistency`:** algunos servidores pueden expulsar por archivos modificados.
  Depende de cada servidor.
- **Mayúsculas:** la versión nativa corre en Linux, que distingue mayúsculas.
  Mantén en minúsculas los nombres de carpetas, rutas y la línea de `gameinfo.txt`.
- **Conflictos al fusionar:** si dos mods traen el mismo archivo, solo queda uno.
  Revisa los duplicados antes de empaquetar.
- **Tamaño:** VPK v1 admite hasta ~4 GB por archivo. Toda la carpeta `workshop`
  pesa ~785 MB, así que no hay problema.
- **`addoninfo.txt` e imágenes:** no hacen falta dentro de `pak01_dir`.
- **Mods duplicados:** desactiva en *Add-ons* los originales que ya están dentro del
  VPK fusionado, para que no se carguen dos veces.
- **Trabajar fuera del juego:** extrae y fusiona en una carpeta propia; copia al
  juego solo el resultado final.

---

## 9. Mantenimiento: qué hacer tras verificar archivos o actualizar

Cada vez que uses **Verificar integridad de los archivos** (o tras algunas actualizaciones),
Steam restaura los archivos originales:

| Se pierde | Cómo recuperarlo |
|---|---|
| Línea `Game modsversus` en `gameinfo.txt` | Repetir el [paso 8](#8-gameinfotxt) |
| Vistas de infectado quitadas (vuelven los 4 archivos) | `mv "$JUEGO"/left4dead2/materials/correction/{ghost,infected}{.raw,.pwl.raw} ~/vpk-test/respaldo_correction/` |

**No se pierden:** la carpeta `modsversus/` (con `pak01_dir.vpk`), `addons/`,
`cfg/autoexec.cfg` ni las opciones de lanzamiento.

---

## 10. Solución de problemas

| Síntoma | Causa probable | Solución |
|---|---|---|
| "Please remove plug-ins before attempting to connect to a VAC secure server" | El juego corre con Proton (o con `-insecure`) | Compatibilidad → Default (nativa); quitar `-insecure` |
| Los mods de versus no se ven | El VPK no se llama `pak01_dir.vpk`, o falta la línea en `gameinfo.txt` | Renombrar; revisar `SearchPaths` |
| Juego oscuro y el brillo no hace nada | OpenGL + Wayland no permite cambiar la gamma | Opción de lanzamiento `-vulkan`; pantalla completa |
| La resolución vuelve a 1920×1200 | `autoexec.cfg` la fuerza | Editar las líneas `mat_setvideomode` |
| `Can't use cheat cvar ...` en la consola | Comandos de `autoexec.cfg` que requieren `sv_cheats` | Normal; esos comandos no tienen efecto online |
| `vpk` genera un archivo "Version: 2" | Falta `-cv 1` | `vpk -c pak01_dir -cv 1 pak01_dir.vpk` |
| `path` no muestra los VPK | Comportamiento normal de L4D2 | Comprobar visualmente en el juego |

---

## 11. Respaldos y archivos de prueba

Todo en `~/vpk-test/`:

| Ruta | Contenido |
|---|---|
| `backup_20261210_1218/gameinfo.txt` | `gameinfo.txt` con `modsversus` (antes de verificar) |
| `backup_20261210_1218/addonlist.txt` | `addonlist.txt` antes de verificar |
| `gameinfo.steam_original.txt` | `gameinfo.txt` limpio de Steam (sin `modsversus`) |
| `addonlist.backup.txt`, `addonlist.antes_limpieza.txt` | `addonlist.txt` antes de las pruebas y de la limpieza |
| `video.txt.antes_brillo` | `video.txt` antes del arreglo del stencil |
| `respaldo_correction/` | Los 4 archivos de vistas de infectado |
| `console_prueba1.log`, `console_prueba2.log`, `console_prueba3.log` | Registros de consola de las pruebas |
| `snapshot_antes.tsv`, `snapshot_despues.tsv` | Lista de archivos del juego antes y después de verificar |
| `orig/`, `ext/`, `pak01_dir/`, `rt/` | Prueba de ida y vuelta con 2 mods |
| `pak01_dir.vpk` | VPK v1 de la prueba |
| `pak01_dir_default.vpk` | Mismo contenido creado sin `-cv 1` (v2, solo como evidencia) |
| `prueba_fusion.vpk`, `pak_test/` | VPK con el marcador `cfg/prueba_vpk.cfg` |

---

## 12. Sugerencias futuras

### Scripts por escribir (en esta carpeta)
1. **`listar_mods.sh`**: tabla de los mods del Workshop con número, nombre (de
   `addoninfo.txt`), tamaño y portada.
2. **`detectar_conflictos.py`**: solo lectura. Lista los archivos repetidos entre
   los mods elegidos y en cuáles aparece cada uno.
3. **`construir_pak.sh`**: copia los mods elegidos, extrae, fusiona en un orden
   definido (prioridad), excluye `addoninfo.txt` e imágenes, empaqueta con `-cv 1` y
   verifica con `vpk -t`.
4. **`instalar.sh`**: respalda el `pak01_dir.vpk` anterior, copia el nuevo a
   `modsversus/`, asegura la línea en `gameinfo.txt` y quita las vistas de infectado.
5. **`restaurar.sh`**: deshace todo (quita la línea, devuelve los 4 archivos de
   `correction`, retira el VPK).
6. **Lista de mods en un archivo** (`mods.txt`): IDs en orden de prioridad, para
   reconstruir el paquete de forma reproducible.

### Limpieza pendiente (opcional)
- Borrar `modsversus/modsversus_consolidado.vpk` (756 MB): ya no se usa.
- Borrar `addons/workshop/modsversus_consolidado/`: archivos sueltos que el juego no carga.
- Reconstruir `pak01_dir.vpk` sin los 21 archivos sueltos de la raíz (capturas,
  `addoninfo.txt`, licencias).
- Revisar en `autoexec.cfg` los comandos que no hacen nada online
  (`mat_force_tonemap_scale`, `r_drawparticles`, `r_ambientfraction`).

### Por investigar
- Si `-vulkan` causa tirones en partidas largas (hay reportes divididos).
- Error de material en un mod: `materials/models/re8_samurai_edge_aw01/sam_ed_aw01_slide.vmt`
  (`KeyValues Error ... got EOF`). Es de un mod del Workshop, no del proceso de fusión.

---

## 13. Fuentes

- [Left 4 Dead 2 in Wayland — CachyOS Forum](https://discuss.cachyos.org/t/left-4-dead-2-in-wayland/10689)
- [Left 4 Dead 2 updated with Vulkan support thanks to DXVK — GamingOnLinux](https://www.gamingonlinux.com/2021/06/left-4-dead-2-updated-with-vulkan-support-thanks-to-dxvk/page=1/)
- [Steam: discusión sobre brillo y opciones de video](https://steamcommunity.com/app/550/discussions/0/830448585302634137)
- [Steam: discusión sobre el arreglo del stencil](https://steamcommunity.com/app/550/discussions/0/2915472677719981302)
- [ProtonDB — Left 4 Dead 2](https://www.protondb.com/app%2F550)
- [Paquete `vpk` de Python (PyPI)](https://pypi.org/project/vpk/)

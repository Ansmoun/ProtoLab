# Validación en hardware real — ProtoLab

> **Estado: probe v1 verificado visualmente en HD Graphics 2000; el resto de
> las validaciones conserva sus campos `PENDIENTE`.** No se inventan métricas
> ni resultados de hardware no reportados.

## Cómo ejecutar

Desde la copia local documentada en `MAQUINA-ANSMOUN.md`:

```bash
cd /home/ansmoun/proyectos/Protolab && git fetch origin && git checkout main && git pull --ff-only origin main
bash scripts/test_on_hardware.sh
bash scripts/verify_hardware.sh
bash scripts/test_mouse_grab.sh
```

`test_on_hardware.sh` instala solamente los paquetes que falten y **no instala
raylib**. `verify_hardware.sh` requiere `DISPLAY` apuntando a Xorg real; no
arranca Xvfb. `test_mouse_grab.sh` es interactiva y usa una ventana real.
Los logs y el resumen automático se guardan en `/tmp/protolab-hardware/`
(configurable con `RESULTS_DIR`).

Si el equipo solo usa Wayland, documenta esa limitación: las pruebas windowed de
este kit no son válidas sin Xorg. Xvfb solo sirve como alternativa headless
explícita y no como validación de hardware windowed.

## Inventario del equipo

| Dato | Valor |
|---|---|
| OS / versión Void | PENDIENTE |
| CPU | Intel Celeron 847 (2 núcleos, 2 GB según `MAQUINA-ANSMOUN.md`; confirmar) |
| GPU / modelo exacto | PENDIENTE |
| Kernel | PENDIENTE |
| Driver / Mesa | PENDIENTE |
| Xorg | PENDIENTE |
| OpenGL / GLSL | PENDIENTE |
| Renderer OpenGL | PENDIENTE (debe ser GPU, no llvmpipe/swrast) |
| Compilador | PENDIENTE |
| DISPLAY | PENDIENTE |

El renderer actual solicita GL 3.3 Core y shaders `#version 330 core`: se
requiere OpenGL/GLSL **3.3 o superior**. El modelo de GPU no debe darse por
compatible solo por el nombre del CPU.

## Resultados automáticos

Completar con la salida de `scripts/verify_hardware.sh` y los logs de
`/tmp/protolab-hardware/`.

| # | Prueba | Resultado | Evidencia |
|---|---|---|---|
| 1 | `grender3d` test con Xorg real | PENDIENTE | PENDIENTE |
| 2 | `ginput` test | PENDIENTE | PENDIENTE |
| 3 | `ginput` test X11 con DISPLAY real | PENDIENTE | PENDIENTE |
| 4 | Build de `demo_fps_probe` y `demo_fps_probe_v2` | PENDIENTE | PENDIENTE |
| 5 | `demo_fps_probe --once` (headless por diseño) | PENDIENTE | PENDIENTE |
| 6 | `demo_fps_probe --frames 100` windowed | exit 0 reportado | Sección “Probe v1 en hardware real” |
| 7 | `demo_fps_probe_v2 --frames 100` windowed | PENDIENTE | PENDIENTE |
| 8 | Comparación instancing OFF/ON | PENDIENTE | PENDIENTE |

`verify_hardware.sh` ejecuta el binario X11 de `ginput` directamente porque el
target `test_x11` del Makefile contiene `DISPLAY=:99` literalmente. Esto evita
validar accidentalmente contra Xvfb; el mismo binario se ejecuta con el DISPLAY
real del equipo.

### Rendimiento

Las métricas automáticas miden el tiempo total del proceso, incluyendo init y
cleanup; no son FPS puros del bucle de render.

| Entorno | Instancing | Draw calls | Tiempo de 100 frames | ms/frame | FPS |
|---|---|---:|---:|---:|---:|
| Sandbox llvmpipe (no es hardware) | OFF | 6700 en 100 frames (67/frame) | 0.308 s promedio | ≈3.080 | ≈324.68 |
| Sandbox llvmpipe (no es hardware) | ON | 100 en 100 frames (1/frame) | 0.295 s promedio | ≈2.950 | ≈338.98 |
| Hardware real | OFF | PENDIENTE | PENDIENTE | PENDIENTE | PENDIENTE |
| Hardware real | ON | PENDIENTE | PENDIENTE | PENDIENTE | PENDIENTE |

Los valores aproximados de ms/frame y FPS del sandbox se derivan de los tiempos
promedio indicados. Referencia adicional del sandbox llvmpipe, también no válida
como hardware: 100 frames no mostraron una mejora sustancial (0.308 s OFF frente a 0.295 s ON);
1000 frames dieron 1.491 s OFF frente a 1.523 s ON. En GPU real hay que medir de
nuevo, sin asumir una aceleración.

## Prueba manual de pointer grab

Ejecutar `bash scripts/test_mouse_grab.sh` y responder sus preguntas. Copiar el
informe generado en `/tmp/protolab-hardware/mouse-grab-results.md` aquí.

| Comprobación | Resultado | Evidencia / observaciones |
|---|---|---|
| Mouse-look infinito, sin detenerse en el borde | PENDIENTE | PENDIENTE |
| ESC cierra la ventana correctamente | PENDIENTE | PENDIENTE |
| Cursor vuelve a su posición original | PENDIENTE | PENDIENTE |

Si alguna comprobación falla, registrar una entrada con el formato siguiente y
classificarla como código del motor o entorno X11/WM/driver:

```markdown
## DEF-HARDWARE-001: <título>

- Módulo / entorno: <ginput_x11 | grender3d | X11/WM/driver>
- Severidad: bloqueante | degradante | cosmético
- Repro mínimo: <pasos>
- Esperado: <comportamiento>
- Real: <comportamiento observado>
- Evidencia: <log, exit code, descripción visual>
- Decisión: pendiente
```

## Problemas encontrados y clasificación

| Problema | Evidencia | ¿Código del motor o entorno? | Acción |
|---|---|---|---|
| PENDIENTE | PENDIENTE | PENDIENTE | PENDIENTE |

## DEF-012: grender3d requiere GL/GLSL superior al disponible en HD Graphics 2000

- Módulo: grender3d
- Severidad original: bloqueante hasta validar el probe en hardware GL 3.3
- Estado: RESUELTO en hardware real para el probe v1 windowed
- Hardware: Celeron 847, Intel HD Graphics 2000 (Sandy Bridge, SNB GT1), Mesa 26.2.8
- GL max: 3.3 Core Profile / GLSL 3.30
- Evidencia glxinfo:
  * `OpenGL renderer string: Mesa Intel(R) HD Graphics 2000 (SNB GT1)`
  * `OpenGL core profile version string: 3.3 (Core Profile) Mesa 26.2.8`
  * `OpenGL version string: 3.3 (Compatibility Profile) Mesa 26.2.8`
- Repro: `DISPLAY=:1 ./examples/demo_fps_probe/build/demo_fps_probe --frames 100` en Void Linux con X11 real
- Esperado: el probe arranca y renderiza
- Real:
  * Las solicitudes GL 4.2/4.1 no son compatibles con este techo de hardware.
  * Con el commit `3335f84` se obtuvo `GLXBadFBConfig`, major opcode 152
    (GLX), Serial number 24, antes de crear la ventana.
- Evidencia de código:
  * El commit `3335f84` ya utilizaba `glXChooseFBConfig` en la línea 156; no
    usaba `glXChooseVisual`. La hipótesis de un Visual legacy no explica el
    error.
  * Los shaders eran `#version 410` en `grender3d.c:36`, `:47`, `:55` y `:72`;
    requerían GLSL 4.1 y no eran compatibles con GLSL 3.30.
  * sokol_gfx documenta fuentes GL `410/430` en `sokol_gfx.h:951-953` y su
    camino de texturas usa `glTexStorage*` de GL 4.2 cuando los headers lo
    habilitan (`:12388-12424`). El wrapper actual no crea imágenes sokol: su
    FBO headless usa `glTexImage2D`; la verificación visual del probe v1 ya
    está realizada, sin extenderla a otros defectos.
- Cambio aplicado y verificado en HD 2000:
  * Contextos GL 3.3 Core en GLX (`grender3d.c:183-189`) y EGL headless
    (`grender3d.c:266-272`).
  * Shaders `#version 330 core` en `grender3d.c:36`, `:47`, `:55` y `:72`,
    sin cambiar su funcionalidad.
  * FBConfig core completo se mantiene en `grender3d.c:147-160`.
  * Sin `MESA_GL_VERSION_OVERRIDE` ni fallback a versiones superiores.
- Verificación post-fix:
  * llvmpipe local (histórico antes de DEF-013): `test_grender3d` exit 0;
    probe `--once` exit 0 con pixel `RGBA(126,141,210,255)`; probe windowed
    100 frames exit 0; `ginput`,
    `test_x11`, `demo_gmesh_render` exit 0 y `demo_ginput_x11` timeout 124
    esperado.
  * HD Graphics 2000: VERIFICADO visualmente con `--frames 1000000`: ventana
    visible, 64 barriles en fila, proyectil orbitando y mouse capturado.
    `--frames 100` también reportó exit 0. El resultado de `--once` en
    hardware no fue reportado en esta ronda.
- Decisión: RESUELTO en hardware real para el probe v1 windowed

## Probe v1 en hardware real (HD 2000, GL 3.3 Core)

- Commit verificado por el reporte de hardware: `9729357`.
- Entorno: Void Linux, Intel HD Graphics 2000 (SNB GT1), Mesa 26.2.8,
  `DISPLAY=:1`.
- Salida glxinfo reportada:
  * `OpenGL renderer string: Mesa Intel(R) HD Graphics 2000 (SNB GT1)`
  * `OpenGL core profile version string: 3.3 (Core Profile) Mesa 26.2.8`
  * `OpenGL version string: 3.3 (Compatibility Profile) Mesa 26.2.8`
- Resultados:

| Prueba | Estado |
|---|---|
| `--once` headless | PENDIENTE de ejecutar en hardware en esta ronda |
| `--frames 100` windowed | exit **0** reportado; asserts pasaron, GLB cargado, mesh en GPU y 100 frames renderizados |
| `--frames 1000000` windowed | VERIFICADO visualmente: ventana abierta y visible; exit code/stderr no reportados |

- Pixel del probe v1 en sandbox llvmpipe (diagnóstico, no medición en HD 2000):
  * Histórico antes de DEF-013: `RGBA(126,141,210,255)`.
  * Actual después de DEF-013: `RGBA(127,127,253,255)`.
  * Causa: gmesh ahora carga los 4 meshes del GLB completo (513 vértices) en
    lugar de solo `meshes[0]` (251 vértices para `props_barriles_cajas.glb`;
    el AK pasó de 60 a 668). El cambio es esperado y correcto; el probe no
    tiene aserción hardcoded y sigue con exit 0.

- Descripción visual verificada:
  * Ventana abierta y visible.
  * 64 cilindros horizontales (barriles del GLB) en fila: instancing OK.
  * Un objeto orbitando por encima (proyectil): model matrix dinámica OK.
  * Mouse capturado: pointer grab funcionando, DEF-004 OK.
  * El color raro de los barriles es esperado: DEF-002 sin iluminación; el
    color deriva de la normal. DEF-002 sigue siendo un defecto conocido.
  * No se reportaron métricas de FPS; no se inventan.
- Confirmación de GL 3.3 Core:
  * VERIFICADO en hardware real para el probe v1 windowed: el render es
    visible y funciona end-to-end. El código configura GL 3.3 Core en GLX y
    EGL, con shaders GLSL 330 core.
  * `--once` en hardware no fue reportado en esta ronda; no se marca como
    verificado. DEF-001, DEF-002, DEF-006, DEF-007 y DEF-008 siguen abiertos.
- Comando manual para observación:

  ```bash
  DISPLAY=:1 ./examples/demo_fps_probe/build/demo_fps_probe --frames 1000000
  ```

  Si no abre la ventana, capturar stderr completo. Si abre en blanco/negro,
  adjuntar evidencia visual antes de revisar cámara, depth test o culling.
- Nota: el probe v1 es una **sonda de defectos, no un juego**. No tiene
  WASD/mouse-look aplicado, arma ni HUD. El FPS integrador con esas funciones
  es la siguiente fase.

## Recomendación

**Probe v1 verificado visualmente en HD Graphics 2000 con GL 3.3 Core.**
DEF-012 queda resuelto para esa ejecución windowed. Esto no valida por completo
el motor ni el FPS integrador: `--once` en hardware no fue reportado, no hay
métricas de FPS y DEF-001, DEF-002, DEF-006, DEF-007 y DEF-008 siguen abiertos.

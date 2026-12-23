# Validación en hardware real — ProtoLab

> **Estado: PENDIENTE DE EJECUCIÓN EN VOID LINUX / XORG REAL.**
> Este archivo no contiene resultados de hardware todavía. No declares el motor
> validado hasta completar las pruebas y sustituir los campos `PENDIENTE`.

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

El renderer exige shaders `#version 410`: se requiere OpenGL/GLSL **4.1 o
superior**. El modelo de GPU no está especificado en la documentación; no se
debe dar por sentada la compatibilidad por el nombre del CPU.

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
| 6 | `demo_fps_probe --frames 100` windowed | PENDIENTE | PENDIENTE |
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

## Recomendación

**Todavía no validado en hardware.** La validación requiere que las pruebas
automáticas terminen en exit 0, que OpenGL/GLSL sea 4.1+ con un renderer de GPU
(real, no llvmpipe/swrast) y que la prueba manual de mouse grab no tenga fallos. Si el hardware reporta una versión GL anterior,
documéntalo como limitación de hardware/driver: el renderer actual no puede
cargar sus shaders `#version 410` sin un trabajo específico, que no forma parte
de este kit.

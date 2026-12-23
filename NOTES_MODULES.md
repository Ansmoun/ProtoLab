# NOTES — Estado de Módulos ProtoLab (v3 Final Corregido)

Fecha: 2026-12-23 (actualizado con gphys3d + grender3d).
Basado en evidencia real: tests + demos compiladas y ejecutadas desde
sus directorios de módulo.
Total: 50 módulos.

## Definición de CATEGORÍAS

- **FUNCIONAL**: build exit 0 + test exit 0 + demo run exit 0 (o timeout 124
  esperado para render loops interactivos). NO significa "revisado
  funcionalmente" — solo significa que compila y ejecuta sin errores. Verificar
  que hace lo que promete requiere revisión de código adicional.

- **SOLO_HEADLESS**: Módulo sin demo en `examples/` o sin target demo en
  Makefile. El núcleo se verifica solo con tests.

- **VACIO**: Módulo sin código fuente .c/.h.

- **PARCIAL**: Test pasa pero demo falla (build error o run error).

## Regla de ejecución de demos

```
# Correcto (funciona desde cualquier CWD):
make -C modules/<mod> demo RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root

# Incorrecto (falla por CWD):
./modules/<mod>/build/demo          # desde repo root
cd /tmp && ./modules/<mod>/build/demo  # desde /tmp
```

`make -C` cambia al directorio del módulo antes de ejecutar, por lo que
los paths relativos (`build/`, `../../examples/`) resuelven correctamente.

## Variables de entorno

```
export LD_LIBRARY_PATH=/workspace/x11root/usr/lib/x86_64-linux-gnu
export DISPLAY=:99
```

## Tabla v3 Final (48 módulos)

| # | Módulo | Test | Demo | Run | TODOs | Categoría |
|---|--------|------|------|-----|-------|-----------|
| 1 | ai | 0 | OK | TIMEOUT(loop) | 0 | FUNCIONAL |
| 2 | audio | 0 | OK | TIMEOUT(loop) | 1(FP) | FUNCIONAL |
| 3 | camera | 0 | OK | TIMEOUT(loop) | 0 | FUNCIONAL |
| 4 | deform | 0 | OK | TIMEOUT(loop) | 0 | FUNCIONAL |
| 5 | ganim | 0 | OK | 0 | 0 | FUNCIONAL |
| 6 | garena | 0 | OK | 0 | 0 | FUNCIONAL |
| 7 | gassets | 0 | OK | 0 | 0 | FUNCIONAL |
| 8 | gbatch | 0 | OK | 0 | 0 | FUNCIONAL |
| 9 | gci | N/A | N/A | N/A | 0 | VACIO |
| 10 | gconf | 0 | OK | 0 | 0 | FUNCIONAL |
| 11 | gconsole | 0 | OK | 0 | 0 | FUNCIONAL |
| 12 | gdraw | 0 | OK | 0 | 0 | FUNCIONAL |
| 13 | geditor | 0 | OK | 0 | 0 | FUNCIONAL |
| 14 | gevent | 0 | OK | 0 | 0 | FUNCIONAL |
| 15 | ginput | 0 | OK | 0 | 1(FP) | FUNCIONAL |
| 16 | gjob | 0 | OK | 0 | 0 | FUNCIONAL |
| 17 | glight | 0 | OK | 0 | 0 | FUNCIONAL |
| 18 | gloc | 0 | OK | 0 | 0 | FUNCIONAL |
| 19 | gmat | 0 | OK | 0 | 0 | FUNCIONAL |
| 20 | gmath | 0 | OK | TIMEOUT(loop) | 0 | FUNCIONAL |
| 21 | gmem | 0 | OK | 0 | 1(FP) | FUNCIONAL |
| 22 | gmesh | 0 | OK | 0 | 1(FP) | FUNCIONAL |
| 23 | gmotor | 0 | OK | 0 | 0 | FUNCIONAL |
| 24 | gnav | 0 | OK | 0 | 0 | FUNCIONAL |
| 25 | gnet | 0 | OK | 0 | 0 | FUNCIONAL |
| 26 | goctree | 0 | OK | 0 | 0 | FUNCIONAL |
| 27 | gpack | 0 | OK | 0 | 0 | FUNCIONAL |
| 28 | gphys | 0 | OK | 0 | 0 | FUNCIONAL |
| 29 | gprofile | 0 | N/A | N/A | 0 | SOLO_HEADLESS |
| 30 | gsave | 0 | OK | 0 | 0 | FUNCIONAL |
| 31 | gscene | 0 | OK | 0 | 0 | FUNCIONAL |
| 32 | gscript | 0 | OK | 0 | 0 | FUNCIONAL |
| 33 | gsprite | 0 | OK | TIMEOUT(loop) | 0 | FUNCIONAL |
| 34 | gstream | 0 | OK | 0 | 0 | FUNCIONAL |
| 35 | gtest | 0 | OK(FIXED) | 0 | 1(FP) | FUNCIONAL |
| 36 | gtiles | 0 | OK | 0 | 1(FP) | FUNCIONAL |
| 37 | gtime | 0 | OK | 0 | 0 | FUNCIONAL |
| 38 | gui | 0 | OK | 0 | 0 | FUNCIONAL |
| 39 | gvfx | 0 | OK | 0 | 0 | FUNCIONAL |
| 40 | gworld | 0 | OK | 0 | 1(FP) | FUNCIONAL |
| 41 | hooks | 0 | OK | 0 | 0 | FUNCIONAL |
| 42 | particles | 0 | OK | TIMEOUT(loop) | 0 | FUNCIONAL |
| 43 | postfx | 0 | OK | TIMEOUT(loop) | 0 | FUNCIONAL |
| 44 | procedural | 0 | OK | TIMEOUT(loop) | 1(FP) | FUNCIONAL |
| 45 | repr3d | 0 | OK | TIMEOUT(loop) | 0 | FUNCIONAL |
| 46 | rlight | 0(FIXED) | OK | TIMEOUT(loop) | 2 | FUNCIONAL |
| 47 | telemetry | 0 | OK(FIXED) | TIMEOUT(loop) | 1(FP) | FUNCIONAL |
| 48 | textures | 0 | OK(FIXED) | TIMEOUT(loop) | 1(FP) | FUNCIONAL |
| 49 | gphys3d | 0 | OK | 0 | 0 | FUNCIONAL |
| 50 | grender3d | 0 | OK | 0 | 0 | FUNCIONAL |

## Conteo Final (suma 50)

| Categoría | Count | Módulos |
|-----------|-------|---------|
| **FUNCIONAL** | 48 | Todos excepto gprofile, gci |
| **SOLO_HEADLESS** | 1 | gprofile (nunca tuvo demo en examples/) |
| **VACIO** | 1 | gci (sin código .c/.h) |
| **PARCIAL** | 0 | — |
| **TOTAL** | **50** | |

## Fixes de Makefile Aplicados

| Módulo | Fix |
|--------|-----|
| textures | `RLDIR`/`RLLIB` → `$(RAYLIB_HOME)/src/` |
| rlight | `xvfb-run` → `DISPLAY=:99` |
| gtest | Agregado `X11ROOT ?= /workspace/x11root`, `xvfb-run` → `DISPLAY=:99` |
| telemetry | Agregado `-L$(X11ROOT)/usr/lib/x86_64-linux-gnu` a LIBDIRS, `xvfb-run` → `DISPLAY=:99` |
| audio | Target `demo` solo compila, nuevo `run_demo` para ejecutar |

## Aclaraciones

1. **TIMEOUT(loop)**: Demos que renderizan en loop interactivo. El exit 124
   de `timeout` es ESPERADO — el demo renderiza correctamente hasta que se
   cierra la ventana o se mata el proceso. No requiere input manual.

2. **ghost (telemetry)**: Binary de test para "modo fantasma" (estado
   inactivo). No es el demo principal. El demo real es `build/demo`.

3. **gprofile**: Nunca tuvo demo en `examples/`. Verificado con `git log
   -- examples/gprofile/` — sin commits. Correctamente SOLO_HEADLESS.

4. **goctree**: El fallo anterior era por captura incorrecta del exit code
   (capturaba `tail` en vez del demo). Con captura correcta: 6/6 fases,
   exit 0. FUNCIONAL.

5. **gphys3d** (nuevo, 2026-12-23): Wrapper C99 sobre Jolt Physics 3D vía
   joltc, linkeo dinámico contra `libjoltc.so` (2.6MB, no estático).
   Demo en `examples/demo_gphys3d/` (consola, sin raylib). Bug de raycast
   corregido: Jolt `CastRay` requiere `inDirection = dir * max_dist` y
   `fraction` en [0,1]. Ver `modules/gphys3d/gphys3d.c`.

6. **grender3d** (nuevo, 2026-12-23): Wrapper C99 sobre sokol_gfx
   (header-only, backend SOKOL_GLCORE). Dual backend: windowed (X11/GLX) y
   headless (EGL surfaceless + FBO, `grender3d_init_headless()` +
   `grender3d_read_pixel()`). Shader manual GLSL #version 410. Demo en
   `examples/demo_grender3d/` (cubo rotando, 600 frames exit 0 en ambos
   modos). Test unitario 5/5 PASS. Binario 367 KB.
   Hardware instancing añadido (DEF-003): API `grender3d_instanced_*`,
   layout de 80 bytes por instancia (mat4 como 4 vec4 + color RGBA) y un
   `sg_draw` por lote. El probe reduce 67 draw calls/frame a 1; el
   rendimiento en llvmpipe queda documentado en DEFECTS.md.

7. **ginput** (extendido, 2026-12-23): Adapter X11 raw nuevo
   (`src/ginput_x11.c` + `.h`) — estado crudo de teclas/ratón leyendo
   eventos X11 no bloqueantes. Comparte Display* con grender3d.
   Test con inyección end-to-end de eventos sintéticos (XSendEvent):
   KeyPress/KeyRelease detectados OK. ASan sin leaks. Demo en
   `examples/demo_ginput_x11/`. El núcleo ginput (GI_*) no se modificó.

8. **Bridge gmesh → grender3d** (nuevo, 2026-12-23): Demo en
   `examples/demo_gmesh_render/` carga GLB con gmesh, adapta layout
   (32B pos+normal+uv → 24B pos+color), dibuja headless. Pixel central
   verifica geometría visible. Ver NOTES_BRIDGES.md.

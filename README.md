# ProtoLab — Laboratorio de módulos de Ansmoun

Repositorio único y exclusivo para **prototipos, módulos y sistemas
reutilizables** en raylib. Cada módulo vive en su propia carpeta y se
consume SOLO por su API pública.

## Estructura

```
modules/      un directorio por módulo; sin demos ni tests dentro
examples/     demos y ejemplos, organizados por examples/<módulo>/
test/         pruebas y smoke tests, organizadas por test/<módulo>/
prototypes/   demos de integración que consumen varios módulos a la vez
headers/      contratos públicos congelados de cabeceras
docs/         documentación del motor (ROADMAP, API, COMPARISON)
```

## Módulos (50)

audio · camera · deform · hooks · ganim · garena · gassets · gbatch ·
gci · gconf · gconsole · gdraw · geditor · gevent · ginput · gjob ·
glight · gloc · gmat · gmath · gmem · gmesh · gmotor · gnav · gnet ·
goctree · gpack · gphys · gphys3d · grender3d · gprofile · gsave · gscene · gscript · gsprite ·
gstream · gtest · gtiles · gtime · gui · gvfx · gworld · ai · particles ·
postfx · procedural · repr3d · rlight · telemetry · textures

### Librerías vendorizadas

| Librería | Lenguaje | Módulo | Propósito |
|---|---|---|---|
| ufbx | C | gmesh | Carga FBX |
| cgltf | C99 | gassets | Carga glTF/GLB (ligera) |
| AssetKit | C | gassets | Carga multi-formato (OBJ, DAE, STL, PLY, 3MF) |
| ozz-animation | C++17 | ganim | Animación esquelética (vía fachada C) |
| Cal3D | C++11 | ganim | Animación esquelética (vía fachada C) |
| Jolt Physics (vía joltc) | C++ | gphys3d | Física 3D (linkeo dinámico .so) |
| sokol_gfx | C (header-only) | grender3d | Render 3D (backend GL core) |
| Box2D | C++ | gphys | Física 2D |
| flecs | C++ | gworld | ECS |
| LuaJIT | C | gscript | Scripting |
| Nuklear | C | gui | UI inmediata |
| enkiTS | C++ | gjob | Threading |

**Nota**: ozz-animation y Cal3D son C++ pero están encapsulados tras
fachadas C puras (`ganim_ozz.h`, `ganim_cal3d.h`). El resto del motor
no toca C++ directamente.

### gphys3d: física 3D sobre Jolt (.so dinámico)

`gphys3d` es un wrapper C99 sobre Jolt Physics 3D usando el binding C
`joltc` (vendorizado en `modules/gphys/vendor/joltc/`). Se linkea
**dinámicamente** contra `libjoltc.so` (2.6 MB) — no se compila Jolt
estáticamente en el binario.

```c
#include "gphys3d.h"

gphys3d_world_t* w = gphys3d_world_create();
gphys3d_add_static_box(w,  10, 0.5, 10,  0, -1, 0);   // suelo
gphys3d_add_dynamic_box(w, 0.5, 0.5, 0.5,  0, 5, 0, 1); // caja que cae
gphys3d_add_character(w,   0.3, 1.8,  3, 2, 0);         // personaje
gphys3d_world_step(w, 1.0f/60.0f);
gphys3d_raycast_t hit = gphys3d_raycast(w, from, dir, max_dist);
gphys3d_world_destroy(w);
```

Demo de consola con asserts: `examples/demo_gphys3d/`
(`make -C examples/demo_gphys3d run`). Test: `modules/gphys3d/test_gphys3d.c`.

> **Bug conocido de joltc**: `JPH_NarrowPhaseQuery_CastRay` requiere que
> `inDirection` esté escalado por la distancia máxima y que `fraction`
> esté en [0,1] (fracción del vector, no distancia). Ver
> `modules/gphys3d/gphys3d.c` para el uso correcto.

### grender3d: render 3D sobre sokol_gfx

`grender3d` es un wrapper C99 sobre **sokol_gfx** (header-only, backend
`SOKOL_GLCORE` — desktop OpenGL). La ventana y el contexto GL se crean
vía **X11/GLX raw** (sokol_app no se usa: su modelo callback es
incompatible con la API poll-based del módulo).

```c
#include "grender3d.h"

grender3d_context_t* ctx = grender3d_init(800, 600, "mi app");
grender3d_mesh_t* mesh = grender3d_mesh_create(ctx, verts, vcount, indices, icount);
while (!grender3d_should_quit(ctx)) {
    grender3d_begin_frame(ctx);
    grender3d_draw_mesh(ctx, mesh, view, proj, model);
    grender3d_end_frame(ctx);
}
grender3d_mesh_destroy(ctx, mesh);
grender3d_shutdown(ctx);
```

- **Vertex formats**: pos(3×f32) + color(3×f32) = 24 bytes; la versión UV
  usa pos(3×f32) + color(4×f32) + uv(2×f32) = 36 bytes
- **Uniform**: mat4 mvp (64 bytes, colonne-major); el pipeline texturizado
  añade tint RGBA y sampler2D
- **Texturas**: `grender3d_texture_create()` sube RGBA8 y
  `grender3d_draw_mesh_textured()` dibuja sub-rangos con UV
- **Instancing**: `grender3d_instanced_create()` +
  `grender3d_draw_mesh_instanced()` dibujan N instancias con un solo
  `sg_draw`. Cada instancia son 20 floats (80 bytes): mat4 model
  colonne-major como cuatro vec4 + color RGBA; `count` se limita a
  `max_instances`. El mesh base debe vivir mientras use el instanced mesh.
- **Shader**: GLSL #version 330 core manual (sin sokol-shdc)
- **Dual backend**: windowed (X11/GLX) y headless (EGL surfaceless + FBO,
  `grender3d_init_headless()` + `grender3d_read_pixel()`, sin X11)
- **Demo**: `examples/demo_grender3d/` (cubo rotando, sin raylib)
  - `make -C examples/demo_grender3d run` → windowed
  - `make -C examples/demo_grender3d run_headless` → headless (sin Xvfb)
- **Test**: `make -C modules/grender3d run_test`

> **Requisitos runtime**: X11 + libGL. En el sandbox se usa llvmpipe
> (software) con variables de entorno especiales — ver
> `/workspace/eglroot/ENV.md` y el target `run` de los Makefiles.

### Input X11 raw en ginput

`ginput` tiene un adapter de bajo nivel sobre X11 (`src/ginput_x11.c`):
mantiene estado crudo de teclas (keysyms presionados) y ratón (botones +
delta acumulado), leyendo eventos X11 de forma no bloqueante.

```c
#include "ginput_x11.h"

ginput_x11_t* input = ginput_x11_create(display, window); /* mismo Display* que grender3d */
ginput_x11_grab_pointer(input);  /* mouse-look infinito (requiere ventana mapeada y con foco) */
while (!ginput_x11_should_quit(input)) {
    ginput_x11_poll_warp(input);  /* poll + warp al centro (1 call/frame) */
    if (ginput_x11_key_down(input, XK_w)) { /* mover */ }
    int dx, dy;
    ginput_x11_mouse_delta(input, &dx, &dy); /* look */
}
ginput_x11_ungrab_pointer(input);
ginput_x11_destroy(input);
```

- Para input simple sin mouse-look infinito, `ginput_x11_poll()` basta.
- `ginput_x11_poll_warp()` re-centra el cursor cada frame para que el
  mouse-look no se detenga en el borde de la ventana (DEF-004).
- Comparte `Display*` con grender3d (el caller pasa el mismo a ambos,
  vía `grender3d_get_display()` / `grender3d_get_window()`)
- Para integrar con el sistema de acciones de ginput (GI_*), el caller
  traduce teclas → `GI_SetButton()` por frame (patrón similar a
  `ginput_raylib.h`)
- Demo: `examples/demo_ginput_x11/` · Test: `make -C modules/ginput test_x11`
  (incluye inyección end-to-end de eventos sintéticos)

### FPS probe

`examples/demo_fps_probe/` — FPS mínimo como **sonda de defectos** del
motor. No es un juego: ejercita las costuras (carga GLB, N instancias,
input, depth, objetos dinámicos) y documenta defectos en `DEFECTS.md`.
El código del probe solo consume módulos; cuando un defecto es arreglable
en motor (p.ej. DEF-004 pointer grab, DEF-005 getters X11), la fix se
aplica al módulo y se documenta en `DEFECTS.md` con evidencia before/after.

El probe v1 no implementa WASD/mouse-look aplicado, arma ni HUD. Para
observarlo visualmente, usar `--frames 1000000` y cerrar con ESC; sin ese
flag el default es 100 frames y la ventana se cierra rápidamente. El FPS
integrador con WASD, mouse-look, arma y HUD es la siguiente fase, no el
probe v1.

Verificado en hardware real: Intel HD Graphics 2000, GL 3.3 Core, Mesa 26.2.8.
El probe muestra 64 instancias del GLB en fila + 1 proyectil orbitando + mouse
capturado.

```bash
# Windowed con Xvfb (requiere DISPLAY + entorno GL)
make -C examples/demo_fps_probe run

# Headless para CI (EGL surfaceless + FBO, sin X11)
make -C examples/demo_fps_probe run_headless

# Un solo frame headless (smoke test CI)
make -C examples/demo_fps_probe once

# Flags del binario:
#   --frames N     número de frames (default 100)
#   --once         == --headless --frames 1
#   --headless     render a FBO sin ventana
#   --instances N  número de instancias del prop (default 64)
```

#### Casos V2 opt-in

```bash
# Construye un binario separado; make demo no enlaza gscene/gworld/Jolt
make -C examples/demo_fps_probe v2

# Casos con readback de pixel headless
./examples/demo_fps_probe/build/demo_fps_probe_v2 --case-gscene --headless
./examples/demo_fps_probe/build/demo_fps_probe_v2 --case-gworld --headless
```

`gscene` y `gworld+gphys3d` son integrables con APIs públicas; este último
requiere sincronización explícita del host. `ganim`, `glight` y `gui`
encontraron bloqueos de bridge y no se implementaron workarounds. Evidencia
y severidades: `DEFECTS_V2.md`.

Requisitos runtime: mismo entorno GL que grender3d —
`LD_LIBRARY_PATH` con eglroot + x11root, `LIBGL_DRIVERS_PATH`,
`__EGL_VENDOR_LIBRARY_FILENAMES`, `DISPLAY=:99` (windowed).
Defectos descubiertos: ver `DEFECTS.md` y `DEFECTS_V2.md` en la raíz del repo.

El roadmap, las reglas y la documentación operativa viven en **Central**
(`Ansmoun/Central`):

- `roadmaps/ProtoLab.md`
- `ordenes/ProtoLab/REGISTRO-MODULOS.md`
- `ordenes/ProtoLab/MAQUINA-ANSMOUN.md`
- `ordenes/ProtoLab/prompts/`

Aquí solo vive código, ejemplos, pruebas y contratos de cabeceras.

## Prototipos

- **pong** — Pong Neón 2D/3D: primer test de integración real (18
  módulos en la 3D). Ver `prototypes/pong/README.md`.

## Documentación

- `docs/ROADMAP.md` — Estado de módulos y gaps vs motores maduros
- `docs/API.md` — Referencia de API pública generada
- `docs/COMPARISON.md` — Comparación exhaustiva vs Unity/Unreal/Godot
- `modules/ganim/docs/BUILD_SIZE.md` — Análisis de tamaños de binario

## Sandbox con raylib

El sandbox puede compilar y ejecutar demos con raylib 6 + RGFW + software
rendering (rlsw). Para configurar el entorno (idempotente):

```bash
bash scripts/setup_raylib_sandbox.sh
```

Esto descarga x11root, clona y parchea raylib 6.2, compila el shim xkb y
arranca Xvfb :99. Variables para usar:

```bash
export LD_LIBRARY_PATH=/workspace/x11root/usr/lib/x86_64-linux-gnu
export DISPLAY=:99
```

## Sandbox con GL (OpenGL software)

El sandbox puede crear contexto OpenGL **4.5 + GLSL 4.50** vía llvmpipe
(Mesa 25.0.7), tanto por **GLX sobre Xvfb :99** (ventana) como por **EGL
surfaceless** (headless, sin X11). Para configurar el entorno (idempotente):

```bash
bash scripts/setup_gl_sandbox.sh
```

Descarga 13 .debs de Debian trixie a `/workspace/eglroot/` (deps de
`libEGL_mesa.so.0`: libxshmfence1, libz3, libdrm_*, libedit, libpciaccess,
wayland, xcb-randr, libsensors, GLVND), arranca Xvfb :99 con GLX y ejecuta
smoke tests GLX + EGL. Variables para usar:

```bash
export LD_LIBRARY_PATH=/workspace/eglroot/usr/lib/x86_64-linux-gnu:/workspace/x11root/usr/lib/x86_64-linux-gnu
export LIBGL_DRIVERS_PATH=/workspace/x11root/usr/lib/x86_64-linux-gnu/dri
export LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe
export __EGL_VENDOR_LIBRARY_FILENAMES=/workspace/eglroot/usr/share/glvnd/egl_vendor.d/50_mesa.json
export DISPLAY=:99
```

Detalles en `/workspace/eglroot/ENV.md`.

## Cómo ejecutar demos

**Recomendado**:

```bash
make -C modules/<mod> demo RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
```

`make -C` cambia al directorio del módulo antes de ejecutar, por lo que los
paths relativos (`build/`, `../../examples/`) resuelven correctamente desde
cualquier CWD (repo root, /tmp, etc.).

**Limitación conocida**: Invocar el binario directamente
(`./modules/<mod>/build/demo` desde repo root) falla porque los demos usan
paths relativos que asumen CWD = directorio del módulo.

**Nota para futuros ports (PS2, embedded)**: Los demos deben resolver rutas
relativas al binario o vía variable de entorno. Pendiente de resolver cuando
se aborde el port.

**Advertencia sobre captura de exit codes**: No uses pipes (`| tail`, `| head`)
para capturar exit codes. El `$?` captura el exit code del último comando del
pipe, no del comando original. Usa:

```bash
./demo > /tmp/out.log 2>&1; echo $?    # Correcto
./demo 2>&1 | tail -5; echo $?          # Incorrecto (captura exit de tail)
```

## Reglas (resumen; la versión completa está en Central)

- Las reglas de ramas y merges están en Central (`PROTOCOLO.md`); APIs
  públicas solo.
- Los módulos pueden llamar a otros módulos (nunca copiar su código:
  se enlazan sus núcleos como hace el Makefile del pong).
- No se salta al siguiente módulo hasta que el actual esté terminado y
  en su mejor estado posible.
- Si una técnica sirve en 2D y en 3D, mejor.
- Investigar cómo lo resuelven los motores maduros y cómo se hacía en
  épocas de hardware limitado; fusionar lo mejor de ambos mundos.
- No reinventar desde 0 ni pegar módulos ajenos enteros: analizar,
  tomar lo bueno y desechar lo malo (p. ej. fórmulas universales de
  física → llamada a librería probada, adaptada y parametrizada).

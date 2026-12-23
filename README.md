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

## Módulos (48)

audio · camera · deform · hooks · ganim · garena · gassets · gbatch ·
gci · gconf · gconsole · gdraw · geditor · gevent · ginput · gjob ·
glight · gloc · gmat · gmath · gmem · gmesh · gmotor · gnav · gnet ·
goctree · gpack · gphys · gprofile · gsave · gscene · gscript · gsprite ·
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
| Jolt Physics (vía joltc) | C++ | gphys | Física 3D |
| Box2D | C++ | gphys | Física 2D |
| flecs | C++ | gworld | ECS |
| LuaJIT | C | gscript | Scripting |
| Nuklear | C | gui | UI inmediata |
| enkiTS | C++ | gjob | Threading |

**Nota**: ozz-animation y Cal3D son C++ pero están encapsulados tras
fachadas C puras (`ganim_ozz.h`, `ganim_cal3d.h`). El resto del motor
no toca C++ directamente.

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

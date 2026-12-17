# ESTADO.md — gscript (módulo 30, P-04, M3-6, ALFA)

## Versión: v0.2.0 — capa fina + binding gworld (comportamiento en script sobre ECS)

### Base (heredada, NO re-trabajada)
LuaJIT 2.1 vendored (MIT, P-04, U69): demo de adopción `demo_lua` 7/7
intacta (único fix: warning preexistente -Wbool-compare en la línea 96,
semántica idéntica verificada con el mismo 7/7).

### Unidad cerrada

**U1 — capa fina de scripting (M3-6, S3).** `src/gscript.h` +
`src/gscript_core.c`:
- Sandbox por estado (`GSCR_New`): solo base/string/table/math; io/os/
  package/jit/debug ausentes; dofile/loadfile/require/load = nil;
  math.random nil (RNG inyectado por el motor, determinismo); print con
  hook al host.
- `GSCR_RegisterFn`/`GSCR_Table`: API C del motor expuesta a Lua.
- `GSCR_DoString`/`GSCR_DoFile`/`GSCR_Call`: todo con pcall +
  `luaL_traceback` (funciona sin abrir la librería debug); error
  capturado con mensaje y estado RECUPERABLE (verificado tras cada
  error del oráculo).
- `GSCR_GetNumber`, `GSCR_Lua` (escape hatch documentado).
- Cero malloc por frame de juego: el host decide la política; el módulo
  solo usa calloc en el New del estado (uno por escena).

**U2 — oráculo 36/0.** `tests/test_gscript.c`: sandbox (6 checks de
superficies prohibidas), librerías seguras presentes, API C, print,
errores de sintaxis/ejecución con traceback, GSCR_Call (args, múltiples
rets, función ausente, error recuperable), DoFile + hot-reload en vivo
(v1→v2 sobre el mismo estado), fichero inexistente/roto, determinismo ×2
(hash de tabla idéntico). ASan+UBSan limpio.

**U3 — criterio S3: BUG CORREGIDO SIN RECOMPILAR.**
`demo/demo_gscript_hotfix.c`: torreta vs objetivo determinista (círculo
r=5). behavior.lua v1 con eje Y invertido → **0 aciertos** (síntoma
medible). A mitad de partida el HOST edita el fichero EN VIVO (escribe
v2 con el signo corregido) y re-ejecuta `GSCR_DoFile` sobre el MISMO
estado y el MISMO binario → **15/15 aciertos**. A/B sin hotfix = 0
aciertos (el hotfix es la causa); traza completa de 240 ticks ×2
**IDÉNTICA byte a byte** (memcmp). HOTFIX_SIN_RECOMPILAR: OK.

**U4 — v0.2: binding gworld×gscript.** `src/gscript_world.h`
(header-only, regla 3 de contracts): tabla Lua `gw` con spawn
(auto-adjunta slot), destroy/alive/count/each (iterador determinista),
get/set de slot de 6 i32. Oráculo 11/0 (`make testworld`) + demo de
comportamiento en script sobre 5 entidades (`make demoworld`, capturas
5/5, A/B, traza ×2 memcmp). 0 warnings, ASan limpio. Pendiente v0.3:
save/load del mundo via GW_Save/GW_Load desde el host (gworld ya lo
tiene; el binding no lo duplica).

### Horas (contador real)
- Cierre de la unidad en el acuse de ESTADO-LAB del cuartel (minutos
  desde epoch de /tmp/jornada_inicio).

### Pendiente (v0.2)
- Bindings reales de gworld/gassets/ginput/gsave (hoy la demo usa una
  API mínima propia `torreta.set_aim`).
- Save/load del estado de scripts vía gsave (serialización controlada).
- Time-slice por frame (presupuesto de instrucciones) si el COORD lo
  pide (JIT medido: 10M iteraciones en 0.036 s, margen sobrado).

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `demo/demo_visual.c` — demo visual nueva contra raylib real: 8 entidades
  movidas por UN script Lua del sandbox (pos(i,t) con pcall + traceback
  cada frame); chunk roto en el tick 150 → error capturado, estado
  RECUPERABLE; HUD con seguro() (sandbox: io/os/math.random ausentes) y
  prints de Lua redirigidos al host.
- `demo/captura_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0; do_ok=1 seguro=1 errores_capturados=1). Comando
  exacto en README (target `make glshot`).
- `tests/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; entidades 627 px,
  banner 2178 px, verdes 649 px, sandbox azul 160 px).
- `tests/ultima_corrida.log` — corrida completa: oráculo 36/36, hotfix
  en vivo 15/15 (A/B sin hotfix 0), binding gworld 11/11, demo LuaJIT
  7/7, ASan+UBSan limpio, demo visual EXIT 0, pixel oracle OK.

**MADURO** según los 4 requisitos del registry.

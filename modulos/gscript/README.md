# gscript — base ADOPTADA: LuaJIT 2.1 (P-04)

Regla de adopción del admin (2026-12-15): base open-source madura + capa fina
amigable propia. Lenguaje elegido por el admin: **Lua**. Base adoptada:
**LuaJIT 2.1** (MIT, fuente completa vendored en `vendor/luajit/`, se compila
con su Makefile y el resultado queda SOLO en `build/` — el vendor queda limpio).

## Demo validada (`make run`, headless) — 7/7 PASS

| # | Característica | Oráculo |
|---|----------------|---------|
| 1 | Script con retorno numérico | `6*7 = 42` |
| 2 | API del motor expuesta a Lua | `motor.pos()/motor.mover()` muta la entidad |
| 3 | Rendimiento JIT | **10M iteraciones en 0.036 s** |
| 4 | Determinismo | hash de tabla idéntico en 2 corridas |
| 5 | Sandbox | estado sin `openlibs` no expone `io`/`os` |
| 6 | Error de script | capturado con mensaje, estado recuperable |

## Por qué LuaJIT

- Elección del admin (2026-12-15), ya dominado en Lane/LaneTK (Lua).
- JIT real: el benchmark corre 275x más rápido que 16.6 ms por 10M ops —
  espacio de sobra para gameplay scriptado dentro del presupuesto del frame.
- El sandbox (estado sin librería estándar) da control total de superficie:
  la capa fina registra SOLO las funciones `gw_*` del motor.

## Plan de integración (unidad de P-04)

1. Capa fina `gw_script_*`: creación de estados por escena, registro de la
   API del motor (gworld/gassets/ginput/gsave), errores con traceback al
   telemetry.
2. **Determinismo**: LuaJIT es determinista para mismo input (verificado);
   regla de estilo: sin os.clock/ni random global del script — RNG inyectado
   por el motor (el RNG determinista de ProtoLab).
3. Save/load del estado de scripts vía gsave (serialización controlada).

## Capa fina v0.1.0 (M3-6, S3)

`src/gscript.h` + `src/gscript_core.c`: cada estado `GSCR_New` es un
SANDBOX — solo base/string/table/math; io/os/package/jit/debug ausentes;
dofile/loadfile/require/load = nil (el script no carga código por su
cuenta); math.random nil (el RNG lo inyecta el motor, determinismo);
print redirigido al host vía hook. Toda ejecución (DoString/DoFile/Call)
va con pcall + traceback: error capturado con mensaje y estado
RECUPERABLE. `GSCR_Table` expone la API C del motor (patrón luaL_Reg).

### Criterio S3 verificado: BUG CORREGIDO SIN RECOMPILAR
`make demo` (demo_gscript_hotfix): torreta headless; behavior.lua v1
tiene el eje Y invertido → 0 aciertos (síntoma medible); el host edita
el fichero EN VIVO y re-ejecuta GSCR_DoFile sobre el MISMO estado y el
MISMO binario → 15/15 aciertos. A/B sin hotfix = 0 (el hotfix es la
causa); traza completa ×2 IDÉNTICA (memcmp).

### Oráculo (F0: bajo gtest)
`make test` — 41 checks gtest: sandbox, API C, print, errores (sintaxis,
ejecución, traceback), GSCR_Call (args/rets/ausente), DoFile +
hot-reload en vivo (v1→v2), fichero inexistente/roto, determinismo ×2
(REAL desde F0: la versión previa comparaba 0==0 — leía lua_tonumber de
una pila que dochunk SIEMPRE limpia; hallazgo y fix en el oráculo, src/
intacto) + fuzz GT_Fuzz 100k (techo F0, semilla 0x67A99: expresiones
contra aritmética C exacta, sandbox por tandas, recuperación tras error)
+ golden del digest (../../test/gscript/golden/fuzz_digest_v1.bin, regen estable) +
presupuesto duro GT_Budget (DoString expresión corta 0.0004 ms <= 0.05,
2026-12-18).
`make asan` — oráculo + binding world + demo hotfix limpios
(ASan+UBSan). 0 warnings (-Wall -Wextra; limpio también el preexistente
de demo_lua.c).

## Binding gworld (v0.2)

`src/gscript_world.h` (header-only, patrón gmotor_time.h): expone el
mundo ECS a Lua como tabla `gw` — spawn (auto-adjunta el slot script),
destroy/alive/count/each (iterador determinista en orden de índice) y
get/set de un slot de 6 i32 (x,y,vx,vy,hp,flags). El mundo sigue
siendo del host: el binding no expone malloc, globals ni superficies
del sandbox.

- `make testworld` (y `make test` lo corre) — oráculo gtest 11/0: CRUD
  desde Lua, lápida (handle muerto nunca resucita ni se itera),
  iterador, determinismo ×2 del hash de mundo, sandbox intacto.
- `make demoworld` — 5 enemigos piensan EN SCRIPT cada tick (caminan
  hacia el jugador y se autodestruyen al llegar): capturas 5/5,
  mundo sin script 0 (A/B), traza ×2 IDÉNTICA.

## Demo visual (madurez autónoma)

8 entidades en pantalla cuyo movimiento lo calcula UN SCRIPT Lua en el
sandbox real (`pos(i, t)` llamada con pcall + traceback cada frame): el
host no mueve nada, solo dibuja lo que el script devuelve. En el tick 150
se ejecuta un chunk roto a propósito: el error se captura con mensaje y el
estado queda RECUPERABLE (banner rojo → el script sigue moviendo las
entidades). El HUD muestra `seguro()` (io/os/math.random ausentes) y los
`print` de Lua redirigidos al host.

```sh
make glshot   # corre 240 ticks, deja ../../examples/gscript/captura_final.png y pasa
              # ../../test/gscript/pixel_oracle.py (oráculo de píxeles, stdlib)
```

## Presupuesto de rendimiento

JIT medido: 10M iteraciones en 0.036 s (benchmark del oráculo, margen
sobrado dentro del presupuesto del frame). Coste por llamada del demo:
8 llamadas pos(i,t) por frame vía GSCR_Call con pcall. Bajo ASan/UBSan
(-O1 instrumentado) los presupuestos se certifican a -O2 nativo
(precedente gconf/gphys).

## Madurez autónoma

Paquete de evidencia: `../../examples/gscript/captura_final.png` (corrida real raylib 6 con
`make glshot`), `../../test/gscript/pixel_oracle.py` (falla si pantalla negra o faltan
las entidades del script / banner / HUD), `../../test/gscript/ultima_corrida.log`
(oráculo gtest 41/41 + fuzz 100k + golden digest + binding gworld 11/11 +
hotfix 15/15 + demo LuaJIT 7/7 + ASan limpio + presupuesto DoString
0.0004 ms <= 0.05, con fecha; unidad F0 2026-12-18).

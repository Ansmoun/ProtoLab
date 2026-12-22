# gscript — REFERENCIAS (puerta 1, testamento v1.0)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`) + código del repo. gscript
no tenía `docs/ENGINE.md` propio: este archivo ES la base documental
(dos mundos + fusión) en formato puerta 1.

## Qué ES gscript aquí

Una CAPA FINA de scripting Lua (LuaJIT 2.1 vendored, MIT) sobre el
motor: sandbox con solo las superficies seguras (string/table/math sin
random), registro de API C del motor, ejecución string/fichero, error
controlado con traceback y estado recuperable, `GSCR_Call` con
args/rets numéricos, hot-reload de fichero (S3), y el binding
`gscript_world.h` (CRUD + slots + iterador determinista sobre gworld).
El scripting NO es el corazón del motor: es la piel que data-driven
barata para gameplay ligero y herramientas.

## Mundo moderno — motores maduros (fichas)

| Fuente | Qué miraba | Qué adopta gscript |
|---|---|---|
| `defold/bravo-D23-dmscript.md` (instancias de script: self por tabla de contexto, callbacks con 4 refs separadas, guardia de pila `DM_LUA_STACK_CHECK`, tipos por hash) | cómo la capa C convive con la pila Lua sin corromperla | SÍ la disciplina de pila: TODO handler C deja la pila balanceada y los errores se capturan con `lua_pcall` (mensaje + traceback, estado RECUPERABLE — jamás un `lua_error` que mata el host). SÍ la idea de "lo que el script ve del motor es una tabla de funciones registradas" (`GSCR_RegisterFn`/`GSCR_Table`). NO: instancias de script con self/contexto por userdata, coroutinas con refs separadas, tipos por hash — v1 es stateless entre llamadas salvo los globals del propio Lua. |
| `defold/bravo-D10-comp-script-lifecycle.md` + `godot/bravo-G1-scripting.md` (ciclo de vida del componente script: init/update/on_input por nodo; GDScript compilado a bytecode de VM propia) | cuánto lenguaje propio vale la pena | Confirmación del descarte: gscript NO inventa lenguaje ni VM (GDScript/Defold script component son proyectos enteros). Se adopta la forma de INTEGRACIÓN mínima: el host llama funciones del script con args/rets numéricos acotados (`GSCR_Call`, doubles), como los callbacks de componente — pero sin ciclo de vida automático por nodo (el juego decide cuándo llamar). |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | SÍ: sandbox SIN `math.random`/`math.randomseed`/os/io/reloj — un script NO puede introducir no-determinismo; el oráculo verifica el sandbox vacío Y corre un script de 2000 iteraciones dos veces exigiendo resultado idéntico. La unidad F0 añade fuzz de 100k expresiones deterministas contra modelo C exacto. |
| `verificacion/*` (práctica de la casa) | verificación entre pares | Oráculos (36 + 12 checks) migrados a gtest 1:1, fuzz `GT_Fuzz` con invariantes por op, golden byte a byte, presupuesto `GT_Budget` con límite duro. |

## Mundo de época — hardware limitado

- **Lua 5.1 / LuaJIT de la era PS2-X360**: scripting barato en RAM y
  CPU; se vende LuaJIT 2.1 (MIT) y se usa tal cual, SIN patches: la
  capa propia (gscript_core.c, ~200 líneas) es mínima y auditable.
- **Hot-reload de consola de desarrollo**: re-ejecutar el fichero y que
  las funciones re-definidas vivan SIN reiniciar (S3): `GSCR_DoFile`
  dos veces con VERSION distinto — el oráculo lo exige.
- Se toma de la época: un solo estado global por módulo, sin hilos,
  errores como valores, presupuestos fijos.

## Práctica del repo que gscript ya sigue

- Sandbox cerrado por LISTA NEGRA verificada (io/os/package/jit/debug,
  dofile/loadfile/require/load, math.random) + lista blanca usada
  (string/table/math.abs).
- `print` redirigido al host (callback inyectable) — el script nunca
  toca stdout del motor sin permiso.
- Errores como valores: 0 OK, -1 error de ejecución, -2 función
  ausente; mensaje con traceback en el buffer del caller.
- ×gworld: binding determinista (`gw.each()` en orden de id), lápidas
  (handle muerto jamás resucita), sandbox intacto tras el binding.

## Qué se descarta y por qué

- **Lenguaje propio / VM propia** (GDScript): coste desproporcionado;
  LuaJIT ya da JIT + FFI auditado y vendible (MIT).
- **Componentes script con ciclo de vida automático** (Defold D10,
  Godot G1): el motor de la casa no tiene grafo de nodos que notificar;
  el juego llama `GSCR_Call` explícitamente (una sola política).
- **Coroutinas / timers de script / callbacks con refs** (D23): estado
  oculto entre frames = fuente de no-determinismo y fugas de refs; v1
  es stateless (los globals de Lua son el único estado, visible).
- **FFI expuesto al script**: superficie insegura (memoria arbitraria
  desde Lua); el sandbox la mantiene fuera.
- **Serialización de closures**: innecesaria para el alcance; los
  datos del juego viven en gsave/gworld, no en el script.

## Licencias

- LuaJIT 2.1: MIT — vendored en `vendor/luajit/` (atribución en
  CREDITS.md del repo; se compila desde fuente, el vendor queda limpio).
- Sin código de Godot/Defold: fichas de estudio, solo concepto.

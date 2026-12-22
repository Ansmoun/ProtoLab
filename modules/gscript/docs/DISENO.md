# gscript — DISEÑO (puerta 2, testamento v1.0)

Contrato verificable del módulo. El PORQUÉ vive en
`docs/REFERENCIAS.md` (gscript no tenía MOTOR.md: la base de los dos
mundos está ahí); la fuente de verdad de la API es `src/gscript.h` y
`src/gscript_world.h`. Este documento se escribió ANTES de la unidad de
verificación F0 (migración de oráculos y fuzz a gtest).

## API pública (headers finales)

### `src/gscript.h` — núcleo (10 símbolos)

- Vida: `GSCR_New(GSCR_PrintFn print_fn, void* user) → GSCR*` (NULL
  print_fn = print descartado), `GSCR_Free(s)`.
- Registro de API C: `GSCR_RegisterFn(s, name, lua_CFunction) → 0 | -1`
  (global simple), `GSCR_Table(s, name, const luaL_Reg*) → 0 | -1`
  (tabla global, patrón luaL_Reg NULL-terminado).
- Ejecución: `GSCR_DoString(s, chunk, err, err_cap) → 0 | -1`,
  `GSCR_DoFile(s, path, err, err_cap) → 0 | -1` (hot-reload = llamar
  de nuevo; las funciones re-definidas reemplazan).
- Llamada acotada: `GSCR_Call(s, fn, args, nargs, rets, ret_cap,
  ret_n, err, err_cap) → 0 | -1 (error con traceback) | -2 (fn
  ausente o no función)`; args/rets en double.
- Consulta: `GSCR_GetNumber(s, name, out) → 0 | -1` (ausente o no
  numérico), `GSCR_Lua(s)` (escape hatch documentado, sin abrir
  io/os).

### `src/gscript_world.h` — binding gworld×gscript (v0.2.0)

- `GSCRW_RegisterAndOpen(s, const GWConfig*) → type_id | negativo`:
  registra el componente `script` (slot `GSCRW_Slot{x,y,vx,vy,hp,fl}`
  de 6 doubles) en gworld y abre la tabla global `gw`.
- API Lua `gw`: `spawn()`, `destroy(e)`, `alive(e)`, `count()`,
  `set(e, x,y,vx,vy,hp,fl)`, `get(e) → 6 valores` (0 si muerto),
  `each()` — iterador determinista en orden de id; lápida: el handle
  muerto JAMÁS resucita.

## Estructuras de datos

- Un `GSCR` = un `lua_State` LuaJIT + hook de print: SIN estado propio
  de la capa C salvo los punteros del hook (stateless: el único estado
  entre llamadas son los globals de Lua, visibles y verificables).
- Sandbox por LISTA NEGRA al crear (io/os/package/jit/debug ausentes;
  dofile/loadfile/require/load nil; math.random/randomseed nil) y
  LISTA BLanca cargada (base segura, string, table, math sin random).
- Binding gw: sin estado C nuevo — cada llamada resuelve el handle
  contra gworld (lápida por construcción de gworld).

## Máquina de estados de la ejecución

1. `GSCR_New`: crea LuaJIT, abre SOLO librerías seguras, aplica la
   lista negra, instala el hook de print.
2. `GSCR_DoString/DoFile`: `luaL_loadbuffer` + `lua_pcall` con handler
   de traceback; error → mensaje + traceback en `err`, la pila se
   restaura y el estado queda USABLE (el oráculo lo exige tras cada
   error).
3. `GSCR_Call`: global → función; args double a la pila; pcall; rets
   (hasta ret_cap) a double; -2 sin tocar err si el global no existe.
4. Todo handler C (suma, gw.*) balancea la pila exacta (la disciplina
   de D23 adoptada).

## Códigos de error

0 = OK; -1 = error de ejecución/sintaxis/ejecución Lua (err con
traceback, estado recuperable); -2 = función ausente (Call) o error de
registro; GetNumber -1 = ausente o no numérico. SIN excepciones que
crucen al host: pcall en TODO punto de entrada.

## Límites

- Números: double únicamente en la frontera C↔Lua (args/rets/GetNumber).
- Sin hilos, sin coroutinas, sin FFI expuesto, sin timers de script.
- Un solo hilo de ejecución por GSCR (LuaJIT state no es thread-safe:
  contrato de un solo dueño, como el resto del motor).

## Determinismo (contrato §4.2 verificado)

- El sandbox NO ofrece RNG ni reloj: un script no puede romper el
  determinismo. Mismo script + mismos globals → mismo resultado bit a
  bit (oráculo: 2000 iteraciones ×2 idénticas; F0: fuzz 100k expresiones
  contra modelo C exacto + golden del digest del fuzz).

## Presupuesto (puerta 5, límite duro en el oráculo)

- `GSCR_DoString` de una expresión aritmética corta ≤ 0.05 ms por
  llamada (GT_Budget; se mide a -O2 con LuaJIT compilado, valor
  publicado con fecha en README). Call/DoString compilan el chunk cada
  vez (caché de bytecode = unidad futura, fuera de F0).

## Verificación (puerta 4 de esta unidad)

- Oráculo clásico (36 checks: sandbox, registro API, print, errores con
  traceback + estado vivo, Call args/rets, DoFile + hot-reload, fichero
  inexistente/roto, determinismo ×2) MIGRADO 1:1 a gtest.
- Oráculo ×gworld (12 checks: CRUD, slots, each determinista, lápida,
  sandbox intacto, determinismo ×2) MIGRADO 1:1 a gtest.
- Fuzz `GT_Fuzz` 100k iteraciones (techo F0 módulos críticos): LCG →
  expresiones `return (a) op (b)` y funciones definidas + `GSCR_Call`,
  verificadas contra aritmética C EXACTA en double (valores < 2^26),
  sandbox re-verificado por tandas, digest FNV acumulado con golden
  byte a byte.
- ASan+UBSan sobre oráculo, fuzz y demo hotfix; `make test` = oráculo
  + world + fuzz en un comando.

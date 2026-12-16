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

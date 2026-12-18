# DISENO — gconf pase F0 (2026-12-18, BRAVO)

Puerta 2 del testamento. El núcleo v0.1.0 ya cubre la línea F0 del
roadmap ("INI + hot-reload"): este documento fija superficie de API,
invariantes y los PRESUPUESTOS con límite duro. Sin cambios de código
salvo el oráculo nuevo (tests/test_f0.c) que los mide.

## Superficie de API (resumen; diseño completo en docs/MOTOR.md)

- Vida: `GC_Init(cfg)` / `GC_Shutdown`; presupuesto fijo
  (maxEntries, 64 por defecto), cero malloc en frame.
- Schema: `GC_Define(nombre, tipo, defNum, defStr, min, max)` —
  declarar es CREAR; duplicado = GC_ERR_ARG, lleno = GC_ERR_FULL.
- Autoridad: default ← override (usuario) ← sesión; `GC_Set*` valida y
  aplica el modo (CLAMP/STRICT); `GC_Get*` O(1) por id.
- Hot-reload: `GC_ReloadText` (INI de una pasada) y `GC_ReloadTomlFile`
  (capa TOML vendor MIT); callbacks `GC_OnChange/OffChange`;
  `GC_GetStats` (badLines, unknown, changes, reloads).
- INI roundtrip: `GC_DumpText` (0 = no cabe; dump vacío = cabecera de
  4 bytes).
- Overrides binarios: `GC_DumpOverrides/GC_LoadOverrides` (solo lo
  no-default, roundtrip exacto, clave no declarada = error honesto);
  persistencia real = gsave (GSv_PutBlock + Commit atómico).

## Invariantes (verificados por la suite existente + test_f0)

- I1: el schema es la ley — sin declaración no hay lectura ni escritura;
  una clave no declarada nunca toca estado (Set, Reload, LoadOverrides).
- I2: validación en la frontera: CLAMP satura, STRICT rechaza; el valor
  nunca queda fuera de rango.
- I3: INI roundtrip exacto (dump → reload → mismos valores vigentes);
  dump determinista entre corridas.
- I4: callbacks: un Set que cambia el valor dispara exactamente un
  callback por oyente; valor idéntico no dispara; OffChange desconecta.
- I5: overrides binarios: solo lo no-default; vacío = cabecera de 4
  bytes; LoadOverrides restaura exactamente lo dump-eado.

## Presupuestos (límite duro en tests/test_f0.c, medido 2026-12-18)

| Operación | Límite duro | Condición |
|---|---|---|
| GC_DumpText + GC_ReloadText, 64 ajustes | ≤ 0.05 ms | ciclo completo INI |
| GC_DumpOverrides + GC_LoadOverrides, 64 ajustes | ≤ 0.05 ms | ciclo binario |
| GC_GetInt (lectura O(1)) | ≤ 0.001 ms/op | 1M lecturas |
| GC_SetInt con 4 oyentes | ≤ 0.001 ms/op | 1M sets con callbacks |

Bajo ASan/UBSan los límites van x10 (holgura medida ~x5-x7).

## Oráculo F0 (tests/test_f0.c)

- Invariantes I1-I5 con números exactos + traída a golden SIN timings
  (tests/golden/gconf_f0_trace.golden, FNV registrado; 3 corridas
  idénticas, idéntico bajo ASan/UBSan).
- Presupuestos de la tabla con clock_gettime (CLOCK_MONOTONIC), límite
  duro, holgura ≥ x5 sobre lo medido en nativo.

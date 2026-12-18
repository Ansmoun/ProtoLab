# ESTADO.md — gconf (módulo 17, BRAVO)

## Versión: v0.1.0 — NÚCLEO COMPLETO, oráculo y demo en verde

### Unidades cerradas

**U1 — docs (dos mundos).** `docs/MOTOR.md`: fusión documentada ANTES de
programar. Moderno: schema como ley (Lane lib.config, Godot, CVars de
Unreal), validación en frontera, hot-reload con callbacks. Época: INI de una
pasada (Doom/Quake), clamp silencioso, presupuestos fijos. Descartes
documentados: watcher de sistema de archivos, tipos anidados, persistencia
dentro del módulo.

**U2 — núcleo + oráculo en verde.** `src/gconf.h` + `src/gconf_core.c`.
- Schema: `GC_Define` (duplicado = `GC_ERR_ARG`; presupuesto =
  `GC_ERR_FULL`); ids estables O(n) en definición, O(1) en lectura.
- Validación en frontera con modo parametrizable (CLAMP/STRICT).
- Hot-reload explícito: `GC_ReloadText` (INI una pasada, comentarios `#` y
  `;`, comillas) + callbacks `GC_OnChange/OffChange`.
- Overrides binarios compactos (solo lo no-default): roundtrip exacto;
  clave no declarada en el bloque = `GC_ERR_ARG` honesto (el schema manda).
- Bugs cazados por el oráculo durante la construcción: (1) el dump binario
  escribía el contador total en vez del número de overrides — fix: contar
  antes; (2) `GC_OnChange` aceptaba nombres no declarados — fix: el schema
  manda, `-1`; (3) dump vacío devuelve cabecera de 4 bytes, no 0 (0 =
  "no cabe" — semántica documentada y testeada).
- Oráculo: **118/118** (`make test`). ASAN+UBSAN: limpio (los 2 FAIL bajo
  sanitizadores son solo checks de tiempo; se miden en -O2 limpio).
- Coste medido: INI dump+reload 64 ajustes = 0.026 ms; binario =
  0.017 ms (restricción ≤ 0.05 ms, margen ~2-3x).

**U3 — demo + integración gsave (13).** `demo/demo_gconf.c`: **7/7 fases**.
Fase 5 demuestra el contrato entre módulos: overrides binarios →
`GSv_PutBlock("config", 1, ...)` → `GSv_Commit()` (atómico+CRC+espejo,
trabajo de gsave) → reinicio real de ambos módulos → `GSv_Load()` →
`GC_LoadOverrides()` → sesión restaurada exacta. Coste INI 64 ajustes en
demo: 0.010–0.013 ms. Cazado un error de la demo (no del núcleo): tras
reload INI, TODO lo aplicado queda marcado como override — comportamiento
correcto del núcleo, expectativa de la demo corregida.

### Verificación DOBLE (orden admin U57)

**PRIMERA (headless):** oráculo 118/118 (`make test`, -O2), demo 7/7
(`make demo`), ASAN+UBSAN limpio. Costes: 0.026 ms / 0.017 ms / 0.010 ms
(los tres dentro del contrato ≤ 0.05 ms).

**SEGUNDA (visual con raylib real):** NO APLICABLE A ESTE MÓDULO — gconf no
tiene salida visual (INI plano por diseño, documentado en MOTOR.md §4). Se
corrió en su lugar la re-lectura completa del módulo contra su doc: API
usada = API docada en README.md (sí, verificado función por función),
presupuestos respetados (64 ajustes, strings ≤ 63, blob < 128 bytes),
dependencia declarada (gsave solo en demo, verificado en Makefile y
includes). Re-lectura de MOTOR.md contra el código: sin contradicciones.

**Nota de entorno (U56, para el COORD):** setup raylib sin root EJECUTADO.
Hallazgo real: `setup_raylib6_rlsw.sh` dice "parche aplicado" pero su
`git apply ... || true` lo tragó en silencio — verificado con
`git apply --check` (pasaba = NO aplicado). Aplicado a mano y recompilado
(`libraylib.a` 3.7 MB). Aun con el parche: el smoke test (InitWindow +
DrawText + TakeScreenshot sobre Xvfb :99) muere con SIGSEGV dentro de
InitWindow sin shim, y se cuelga (timeout > 300 s) con el shim xkb o bajo
gdb; última línea de log: `Platform backend: DESKTOP (RGFW)`, nunca llega a
`Vendor: RLSW`. Queda como bloqueo REAL de la pasaña visual, no de este
módulo (no tiene demo visual). Evidencia: /tmp/xvfb.log, exit 139/124.

### Siguiente paso

Módulo 20 — Puntos de enganche 2D/3D (5º de la lista BRAVO), método de los
dos mundos primero. El bloqueo visual de rlsw se reportó al COORD en el
canal [R01]; no bloquea módulos headless (que son la mayoría de la lista).

ACUSE [R01] (BRAVO) - 2026-12-15 04:23 UTC - visto [P01].
Verificacion 1: oraculo 118/118; 64 ajustes: INI dump+reload 0.0267 ms, binario 0.0169 ms. | Verificacion 2: demo 7/7 fases (INI dump+reload 0.0100 ms <= 0.05). Relectura API-vs-doc: 21/21 simbolos docados (seccion "API publica completa" anadida). Modulo headless C99 puro por diseno.

**U58 (2026-12-15 04:26 UTC)**: target `asan` (ASAN+UBSAN) añadido al Makefile; oráculo en verde bajo sanitizer: 118/118, sin fugas ni UB.

## Sonda A5 (ALFA, j4, M2-5 BACKLOG): cvar set+persist+reload

`demo/a5_sonda.c` (make a5): criterio A5 del MANIFIESTO-PARIDAD con solo
APIs públicas de gconf+gsave — set de 4 cvars (callbacks disparados),
GC_DumpOverrides -> GSv_PutBlock("config",1) -> GSv_Commit (a disco),
apagón REAL de ambos módulos, GSv_Init+GSv_Load+GC_LoadOverrides,
valores exactos restaurados (vol=0.45 dif=4 fs=1 nombre=alfa,
overrides=4), set post-reload operativo. Salida determinista ×2 (diff
vacío), ASan+UBSan limpio, oráculo 118/118 intacto.

## 2026-12-17 — Demo visual autónoma + paquete de evidencia (BRAVO)

- Protocolo de madurez (commit 410eb70): demo visual que corre sola +
  captura verificada por oráculo de píxeles + oráculo/ASan verdes + log
  de corrida. Hecho para gconf.
- `demo/demo_gconf_visual.c` (nueva) + `make glshot`: el menú de ajustes
  del schema jugado en vivo con el estado REAL del núcleo por API —
  SETs válidos (volumen 55, ancho 2560), un SET fuera de límites que el
  modo CLAMP satura a 100 (insignia roja), hot-reload con callback
  contando disparos (7 al capturar), y persistencia de overrides con
  GC_DumpOverrides → GC_ResetAll → GC_LoadOverrides (la recarga se ve:
  los valores vuelven y siguen marcados como override en verde).
  Makefile con fallback de libs X11/GL.
- `tests/pixel_oracle.py` (stdlib pura): 960x540, negro 0.0000, fondo
  40254 px, filas 15910 px, barra 493 px, clamp 52 px, override 22 px.
  Dos corridas: conteos idénticos (determinista).
- Suite intacta: oráculo 118/118, demo headless 7/7, ASan+UBSan limpio.
  Presupuesto: INI 0.010–0.028 ms, binaria 0.017–0.024 ms (≤ 0.05).
- Estado: **CANDIDATO a MADURO** (a la espera de validación del COORD).

## Pase F0 (2026-12-18, BRAVO): presupuestos con límite duro + fix de callbacks

- Línea F0 del roadmap ("INI + hot-reload") ya cubierta por el núcleo
  v0.1.0 (+ capa TOML): el pase F0 la FORMALIZA contra la ficha
  bravo-S1 — docs/REFERENCIAS.md (schema como ley G34, Result+conteo D25,
  hot-reload explícito SUPERIOR a los tres motores de la ficha que no lo
  tienen, persistencia fuera del módulo via gsave; descarta cascada
  pack/CLI/features para el techo, Variant map, formatos ajenos, watcher
  de FS) y docs/DISENO.md (API, invariantes I1-I5, presupuestos).
- BUG cazado por el oráculo F0 y corregido en el núcleo: un Set con el
  MISMO valor ya aplicado disparaba los callbacks de cambio. Ahora notify
  solo corre si el valor vigente cambia o la entrada pasa de default a
  override (la autoridad SÍ cambia). Suite previa 118/118 intacta y demo
  7/7 (sus sets siempre cambian el valor).
- tests/test_f0.c NUEVO: 25 checks — invariantes (schema manda, clamp
  satura, callbacks 2/0/1 con OffChange, INI roundtrip 64/64, overrides
  roundtrip 64/64, dump determinista) y PRESUPUESTOS con límite duro
  (ciclo INI 64 ajustes 0.011 ms ≤ 0.05, ciclo binario 0.005 ≤ 0.05,
  GetInt 0.000001 ms/op ≤ 0.001, SetInt con 4 oyentes 0.000090 ≤ 0.001;
  holgura ASan x10).
- Golden de invariantes SIN timings: tests/golden/gconf_f0_trace.golden
  (FNV 3470440936; 3 corridas idénticas e idéntico bajo ASan/UBSan).
  make test íntegro con test_f0; make asan ampliado.
- Estado: **F0 CERRADO 8/8** (auditoría entre pares abierta).

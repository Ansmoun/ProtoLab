# ESTADO.md — gnav (módulo 29, M3-3, ALFA)

## Versión: v0.1.0 — A* grid determinista con presupuesto, oráculo y demo en verde

### Nota de honestidad de sesión
La sesión anterior murió (pérdida de contexto) con gnav A MEDIAS y sin
acuse de apertura en ESTADO-LAB: el oráculo tenía 2 fails y el módulo
no compilaba limpio. Esta jornada retoma, termina y cierra la unidad.
Horas = contador real de esta jornada (epoch de inicio en
/tmp/jornada_inicio): el trabajo heredado de la sesión muerta NO se
infla; lo terminado aquí se declara con el contador al cierre.

### Unidades cerradas

**U1 — docs (dos mundos).** `docs/MOTOR.md`: fusión documentada ANTES
de programar. Moderno: A* heap binario O(log n), heurística octil,
replanificación bajo demanda — coste NO acotado por defecto. Época
(Doom/Quake): BFS sobre tablas, waypoints con radios, coste por tic
como partida del presupuesto — la búsqueda se corta, nunca congela.
Fusión: A* moderno con costes ENTEROS 10/14 (cero floats) + presupuesto
de expansión por búsqueda (`GNAV_SetBudget`) con fail VISIBLE
(`stats.hit_budget`) — el host decide, el motor nunca se cuelga.
Descartes: navmesh/recast, string-pulling, costes por terreno, floats.

**U2 — núcleo + oráculo en verde.** `src/gnav.h` + `src/gnav_core.c`:
- Workspace 100% del host (`GNAV_WORK_BYTES`, un buffer, cero malloc).
- A* heap binario, 8-dir SIN cortar esquinas (diagonal exige los dos
  ortogonales libres), 4-dir con `allow_diag=0`.
- Desempate FIJO (F asc, H asc, índice): caminos reproducibles byte a
  byte.
- `GNAV_ERR_CAP` con buffer corto, sin corromper.
- Oráculo `../../test/gnav/test_gnav.c`: **27 pass, 0 fail** — recta, rodeo sin
  atravesar muro, esquina sin cortar (camino exacto verificado),
  manhattan 4-dir, desempate ×2 (memcmp), inalcanzable con presupuesto
  8 (expanded==8, hit_budget==true), buffer corto, stats >= waypoints.

**U3 — demo determinista con verificación numérica.**
`../../examples/gnav/demo_gnav.c`: perseguidor headless que replanifica cada 30 ticks
hacia un objetivo en patrón determinista (8 paradas, 120 ticks cada
una). Verificación: traza de 300 ticks emitida ×2 desde el mismo
estado → **IDÉNTICA byte a byte** (memcmp); A/B con muro central (hueco
en y=5): la ruta con muro DIFIERE de la libre (memcmp de waypoints) y
NINGÚN waypoint pisa la columna del muro fuera del hueco
(cruza_muro=0). Cero warnings (-Wall -Wextra) y **ASan+UBSan limpio**
en test y demo (`make asan`).

### Horas (contador real)
- Contador al cierre de la unidad: ver acuse en ESTADO-LAB del cuartel
  (minutos desde epoch). Unidad estimada honesta: terminación de gnav
  (fixes del struct, presupuesto, esquina, A/B) + docs + verificación.

### Pendiente (para v0.2)
- Ficha de rescate formal según plantilla (cita file:línea de fuentes
  de época) — pendiente de elegir fuente (id Tech: SOLO concepto GPL).
- Integración con gedit/gmotor: sistema de navegación registrado en el
  editor (marcar celdas sólidas en runtime).

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/gnav/demo_visual.c` — demo visual nueva contra raylib real: el A* real
  sobre grid 24×13 con muros; objetivo en patrulla determinista, cazador
  que replanifica cada 30 ticks (presupuesto 64) y avanza por los
  waypoints; camino restante amarillo, stats del A* en el HUD.
- `../../examples/gnav/captura_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0; replans=8 hit_budget=0). Comando exacto en README
  (target `make glshot`).
- `../../test/gnav/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; muros 5013 px,
  rejilla 2689 px, banner 2145 px, cazador verde 414 px, objetivo azul).
- `../../test/gnav/ultima_corrida.log` — corrida completa: oráculo 27/27, traza ×2
  idéntica, A/B muro DIFERENTE sin pisar sólidos, ASan+UBSan limpio,
  demo visual EXIT 0, pixel oracle OK.

**MADURO** según los 4 requisitos del registry.

## Auditoría entre pares (BRAVO) — 2026-12-17

Verificado en sandbox, TODA la evidencia REPRODUCE:
- `make test`: oráculo 27/27. `make asan` (address+undefined): 27/27
  limpio.
- Hallazgo y FIX de auditoría: `make glshot` no enlazaba sin X11ROOT
  (`-lGLdispatch` incondicional). Corregido con el fallback de la casa
  (wildcard libGLdispatch.so + xvfb-run + LIBGL_ALWAYS_SOFTWARE).
- Post-fix: `make glshot` ×2 → PIXEL_ORACLE_OK (grid con A* cazador→
  objetivo) y capturas byte a byte idénticas a la captura commiteada.
- Veredicto: MADURO se SOSTIENE (bloqueador solo de enlazado, corregido).

## Unidad F0 (CHARLIE, 2026-12-18 UTC) — verificación de la casa (puertas 3-7)

Cola roadmap §3.1. CERO cambios en `src/` y `../../examples/gnav/`: la F0 verifica el
código maduro, no lo rediseña.

- **Puertas 1-2** (commit c646096): `docs/REFERENCIAS.md` (ficha
  ia/alfa-AB-ia: la IA no existe como pieza de motor en ninguna
  referencia — núcleo determinista sin malloc como contrato; ficha
  godot bravo-G3-tilemap: navegación por celdas sobre bitmap del host)
  y `docs/DISENO.md` (invariantes 1-8, modelo BFS exacto, golden,
  presupuesto).
- **Oráculo gtest** `../../test/gnav/test_gnav.c` migrado 1:1: **29 checks,
  0 fallos** (antes 27 sin framework; +budget==8 en NOROUTE y +stats
  contables explícitos).
- **Fuzz** `../../test/gnav/fuzz_gnav.c` (NUEVO): GT_Fuzz **20000 iteraciones**,
  semilla 0x6E47C1, grid aleatorio 6..20 por iteración, modelo EXACTO
  BFS con la misma vecindad y regla de esquinas; invariantes por op
  (códigos 1-11). **0 fallos.** Hallazgo del modelo: origen==destino
  → OK con n=0, camino vacío legítimo (modelado, no bug).
- **Golden** `../../test/gnav/golden/fuzz_lotes_v1.bin`: digest FNV-1a 64 por
  iteración; regen ×2 sha256 IDÉNTICO (6cfb6188…).
- **Presupuesto** `GT_Budget`: GNAV_Path replan 24×13 = **0.0015 ms
  <= 0.05 ms** (20000 replans; bajo ASan 0.0078 ms, SOLO reporte con
  GT_ASAN=1 exportado por el target asan, método casa).
- `make demo` intacto (traza ×2 IDÉNTICA, A/B muro sin pisar sólidos).
- `make asan`: oráculo 28/0 + fuzz 2/0 + demo, limpio.
- Evidencia: `../../test/gnav/ultima_corrida.log` (2026-12-18T01:35Z).

**Estado en REGISTRO: F0 EN CURSO 7/8 — pendiente puerta 8 (auditoría
de par). NO se re-declara MADURO desde esta unidad.**

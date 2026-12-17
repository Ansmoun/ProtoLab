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
- Oráculo `tests/test_gnav.c`: **27 pass, 0 fail** — recta, rodeo sin
  atravesar muro, esquina sin cortar (camino exacto verificado),
  manhattan 4-dir, desempate ×2 (memcmp), inalcanzable con presupuesto
  8 (expanded==8, hit_budget==true), buffer corto, stats >= waypoints.

**U3 — demo determinista con verificación numérica.**
`demo/demo_gnav.c`: perseguidor headless que replanifica cada 30 ticks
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
- `demo/demo_visual.c` — demo visual nueva contra raylib real: el A* real
  sobre grid 24×13 con muros; objetivo en patrulla determinista, cazador
  que replanifica cada 30 ticks (presupuesto 64) y avanza por los
  waypoints; camino restante amarillo, stats del A* en el HUD.
- `demo/captura_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0; replans=8 hit_budget=0). Comando exacto en README
  (target `make glshot`).
- `tests/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; muros 5013 px,
  rejilla 2689 px, banner 2145 px, cazador verde 414 px, objetivo azul).
- `tests/ultima_corrida.log` — corrida completa: oráculo 27/27, traza ×2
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

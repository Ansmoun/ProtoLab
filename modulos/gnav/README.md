# gnav — P-IA: navegación A* en grid (módulo 29, M3-3)

A* determinista sobre grid con presupuesto de expansión. La IA del
laboratorio encuentra rutas evitando muros sin poder congelar el frame:
si la búsqueda agota su presupuesto, falla de forma VISIBLE y el host
decide qué hacer.

## Contrato (src/gnav.h)

- `GNAV_WORK_BYTES(w,h)` — bytes del workspace; UN buffer del host
  (g/f/closed/heap/came_from viven ahí; el módulo jamás llama malloc).
- `GNAV_Init(g, w, h, solid, workspace)` — mapa sólido/libre del host
  (1 byte por celda) + workspace.
- `GNAV_SetBudget(g, max_expanded)` — presupuesto de nodos expandidos
  por búsqueda (default: el grid entero; 0 = vuelve al default).
  Agotarse = `GNAV_ERR_NOROUTE` + `stats.hit_budget` (fail visible).
- `GNAV_Path(g, x0,y0, x1,y1, allow_diag, out, max_out, out_n)` —
  escribe waypoints (int16 intercalados) SIN origen y CON destino.
  8-dir SIN cortar esquinas (diagonal exige sus dos ortogonales
  libres); `allow_diag=0` reduce a 4-dir. Costes enteros 10/14.
  `max_out` insuficiente = `GNAV_ERR_CAP` sin corromper.
- `GNavStats` — expanded/budget/hit_budget/waypoints: lectura directa
  para telemetry (12).

Determinismo: desempate fijo (F asc, H asc, índice de celda), cero
floats, cero rand, cero reloj. Dos búsquedas desde el mismo estado
producen el mismo camino byte a byte.

## Verificación (números, no a ojo)

- `make test` — oráculo 27/0: recta, rodeo de muro sin atravesarlo,
  esquina sin cortar (camino exacto (1,2)→(2,2)), 4-dir manhattan,
  desempate ×2 idéntico (memcmp), inalcanzable con presupuesto 8
  (expanded==8, hit_budget), buffer corto (ERR_CAP).
- `make asan` — test y demo limpios bajo ASan+UBSan.
- `make demo` — perseguidor headless que replanifica cada 30 ticks
  hacia un objetivo en patrón determinista: traza ×2 IDÉNTICA byte a
  byte, y A/B con muro central: la ruta con muro DIFIERE de la ruta
  libre (memcmp) y NINGÚN waypoint pisa el muro.

Fusión de los dos mundos documentada en `docs/MOTOR.md`.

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

- `make test` — oráculo gtest 29/0 (migración 1:1 del oráculo clásico):
  recta, rodeo de muro sin atravesarlo, esquina sin cortar (camino
  exacto (1,2)→(2,2)), 4-dir manhattan, desempate ×2 idéntico (memcmp),
  inalcanzable con presupuesto 8 (expanded==8, hit_budget), buffer
  corto (ERR_CAP), stats contables — más el FUZZ determinista de la
  casa (GT_Fuzz, 20000 iteraciones, semilla 0x6E47C1) con modelo EXACTO
  BFS: 0 fallos, golden byte a byte `../../test/gnav/golden/fuzz_lotes_v1.bin`
  (regen ×2 sha256 idéntico 6cfb6188…).
- `make asan` — oráculo + fuzz + demo limpios bajo ASan+UBSan.
- `make demo` — perseguidor headless que replanifica cada 30 ticks
  hacia un objetivo en patrón determinista: traza ×2 IDÉNTICA byte a
  byte, y A/B con muro central: la ruta con muro DIFIERE de la ruta
  libre (memcmp) y NINGÚN waypoint pisa el muro.

## Presupuesto (medido 2026-12-18, a -O2)

- `GNAV_Path` replan 24×13 (grid del demo): 0.0015 ms <= 0.05 ms
  (20000 búsquedas promediadas, `GT_Budget`). Bajo ASan 0.0078 ms,
  SOLO reporte con `GT_ASAN=1` (método casa, cf. gsprite/telemetry).

Fusión de los dos mundos documentada en `docs/MOTOR.md`.

## Demo visual (madurez autónoma)

El A* REAL de gnav sobre un grid 24×13 con muros: el objetivo patrulla un
patrón determinista, el cazador replanifica cada 30 ticks con presupuesto
de 64 nodos y avanza por los waypoints. Se dibujan el grid, los muros, el
camino restante (amarillo), cazador (verde) y objetivo (azul), con las
stats de la última búsqueda (expandidos/presupuesto, hit_budget).

```sh
make glshot   # corre 240 ticks, deja ../../examples/gnav/captura_final.png y pasa
              # ../../test/gnav/pixel_oracle.py (oráculo de píxeles, stdlib)
```

## Presupuesto de rendimiento

Cero malloc (workspace del host, `GNAV_WORK_BYTES`), cero floats, cero
reloj, desempate fijo. La búsqueda nunca congela el frame: agotar el
presupuesto es un fail VISIBLE (`hit_budget`). Bajo ASan/UBSan (-O1
instrumentado) los presupuestos se certifican a -O2 nativo (precedente
gconf/gphys).

## Madurez autónoma

Paquete de evidencia: `../../examples/gnav/captura_final.png` (corrida real raylib 6 con
`make glshot`), `../../test/gnav/pixel_oracle.py` (falla si pantalla negra o falta
el grid con muros / cazador / objetivo / stats), `../../test/gnav/ultima_corrida.log`
(oráculo 27/27 + traza ×2 idéntica + A/B muro + ASan limpio, con fecha).

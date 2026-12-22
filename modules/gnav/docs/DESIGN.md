# gnav — DISENO.md (puerta 2: diseño verificado antes del código F0)

Unidad F0 (cola roadmap §3.1): añadir la UNIDAD DE VERIFICACIÓN al
módulo 29 sin tocar `src/` (cero cambios salvo bug con regresión).
El módulo ya está MADURO (commit 49e7bc0); esta unidad lo somete a las
puertas del roadmap: oráculo gtest 1:1, fuzz con modelo exacto, golden
byte a byte y presupuesto medido.

## API pública verificada (gnav.h, 89 líneas)

- `GNAV_Init(g, w, h, solid, workspace)` — el bitmap de sólidos y el
  workspace son del HOST (`GNAV_WORK_BYTES(w,h)` = 16 bytes/celda:
  g int32 + f int32 + closed u8 + heap u16 + came_from u16). Cero
  malloc en toda la vida del módulo.
- `GNAV_SetBudget(g, max_expanded)` — 0 = default (grid completo).
- `GNAV_Path(g, x0,y0, x1,y1, allow_diag, out, max_out, out_n)` —
  devuelve `GNAV_OK` / `GNAV_ERR_ARG` / `GNAV_ERR_NOROUTE` /
  `GNAV_ERR_CAP`; waypoints int16 intercalados SIN origen, CON destino.
- `GNavStats` post-búsqueda: `expanded`, `budget`, `waypoints`,
  `hit_budget`.

## Invariantes que la unidad F0 convierte en checks

1. **Determinismo bit a bit** (contrato con gsave/gnet/replay): la
   misma consulta → mismo camino byte a byte. Desempate fijo
   (F, H, índice).
2. **Cero corte de esquinas**: la diagonal (x,y)→(x+1,y+1) exige
   (x+1,y) y (x,y+1) libres.
3. **Nunca un waypoint pisa sólido** ni atraviesa muros.
4. **Coste entero consistente**: el coste del camino devuelto es la
   suma de 10/14 de sus pasos (sin floats).
5. **Fail visible acotado**: presupuesto agotado → `GNAV_ERR_NOROUTE`
   con `stats.hit_budget==true` y `expanded==budget`; jamás se cuelga.
6. **Buffer corto** → `GNAV_ERR_CAP` sin corromper memoria.
7. **Errores de argumento** → `GNAV_ERR_ARG` (coordenadas fuera,
   origen/destino sólido, out NULL).
8. **Stats contables**: `waypoints==out_n`, `expanded>=waypoints`.

## Máquina de estados del fuzz (modelo exacto)

`../../../test/gnav/fuzz_gnav.c` con `GT_Fuzz` (≥10000 iteraciones, LCG de gtest,
semilla fija grabada). Cada iteración:

1. Genera un grid aleatorio W×H (W,H ∈ [6,20]) con densidad de sólidos
   ~20%, marco incluido — desde el LCG, determinista.
2. Elige origen/destino libres; ejecuta `GNAV_Path` con allow_diag
   variado y presupuesto variado (a veces ajustado para forzar
   `hit_budget`).
3. **Modelo exacto en el propio test**: BFS sobre el MISMO grid
   calcula alcanzabilidad (esperado OK vs NOROUTE/ARG) y, si hay
   camino, verifica invariante a invariante: waypoints dentro de
   rango, sin sólidos, pasos legales 8-dir (4-dir si allow_diag=0),
   sin corte de esquinas, coste total = suma 10/14, extremo final =
   destino. Además re-ejecuta la misma consulta y exige memcmp
   idéntico (determinismo).
4. Digest FNV-1a 32 del camino+stats por iteración → acumulado.
5. Al terminar escribe el golden (`GT_Golden`) con el digest final y
   una traza de resúmenes: `../../../test/gnav/golden/fuzz_lotes_v1.bin` —
   regen ×2 con sha256 idéntico.

El modelo es EXACTO (alcanzabilidad por BFS), no heurístico: un camino
OK exige alcanzabilidad BFS; un NOROUTE exige no-alcanzabilidad o
presupuesto agotado con hit_budget coherente.

## Golden y presupuesto

- `../../../test/gnav/golden/fuzz_lotes_v1.bin`: digest del fuzz + resumen por
  bloque. Regen ×2 → sha256 idéntico antes de commit.
- `GT_Budget`: `GNAV_Path` sobre el grid 24×13 del demo (replan del
  cazador) — techo 0.05 ms (puro cómputo entero, sin I/O). Bajo ASan
  el presupuesto se mide igual; si el instrumento lo rompe, se exporta
  `GT_ASAN=1` en el target asan y se SOLO reporta (método casa).

## Límites y no-objetivos

- No se cambia la API ni la heurística ni el desempate: la F0 verifica,
  no rediseña. Cualquier hallazgo → bug con regresión documentada.
- 4-dir (`allow_diag=0`) = Dijkstra por manhattan, costes 10: se
  verifica como caso, no como modo separado.
- gnav NO es de los 6 módulos críticos (techo de fuzz 100k): 20.000
  iteraciones.

## Verificación de la unidad

- `make test` — oráculo gtest migrado 1:1 (27 checks actuales + nuevos
  de presupuesto y determinismo) + fuzz.
- `make demo` — traza headless ×2 idéntica (se conserva).
- `make asan` — oráculo + fuzz + demo bajo ASan/UBSan.
- `../../../test/gnav/ultima_corrida.log` actualizado con fecha UTC y números reales.

Estados del REGISTRO: gnav queda `F0 EN CURSO 7/8` (pendiente puerta 8
= auditoría de par). NUNCA se declara MADURO desde esta unidad.

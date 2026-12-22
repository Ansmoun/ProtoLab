# DISEÑO — gevent F0: filtrado por tag + tráfico del bus (v0.2.0)

## Problema

1. Un suscriptor del canal `danio` que solo quiere los golpes del
   jugador termina filtrando a mano dentro del callback: lógica
   repartida y despachos desperdiciados.
2. `GEVStats` global responde CUÁNTO circula, no POR QUIÉN: sin
   tráfico por evento no se puede presupuestar la cola del frame.

## Contrato (aditivo)

### Filtro por tag en la suscripción

- `int GEV_OnTag(const char* evento, GEVCallback fn, void* userData,
  int prioridad, uint32_t tag, uint32_t mask)` — como `GEV_On` y el
  suscriptor SOLO recibe eventos con `(ev->tag & mask) == tag`.
- `mask == 0` = sin filtro (pasa todo): `GEV_On`/`GEV_OnOnce` son
  exactamente `GEV_OnTag(..., 0, 0)`.
- Un evento que no pasa el filtro NO es un skip: el filtro es parte de
  la suscripción (como el nombre del canal). El orden de prioridad y
  FIFO se evalúa SOLO entre suscriptores que pasan el filtro.
- Devuelve id o -1 (mismas validaciones que GEV_On).

### Tráfico por evento

- `GEV_TRAFFIC_MAX 16` — tabla fija de nombres en orden de PRIMERA
  aparición (determinista). Llena: los eventos nuevos no se rastrean
  (el global sigue contando todo).
- `GEVTraffic { char nombre[GEV_MAX_NAME+1]; uint32_t emitted,
  dispatched, skipped, drops; }`.
- `uint32_t GEV_TrafficCount(void)`; `const GEVTraffic*
  GEV_TrafficAt(uint32_t i)` — NULL fuera de rango.
- Conteo: `emitted`/`drops` en emit_common (cola y EmitNow), 
  `dispatched`/`skipped` en el pase de despacho (cooldown cuenta skip,
  filtro NO). Se resetea con Init.

## Semántica determinista

- El despacho de un msg recorre activos con nombre igual Y filtro que
  pasa; el resto idéntico (msgId, once, cooldown, prioridad desc, FIFO).
- Tráfico actualizado en los MISMOS puntos que el global (un solo
  lugar de verdad por contador).

## Presupuesto (puerta 5)

- Overhead del filtro: una AND + comparación por suscriptor escaneado.
- Emit+Tick medio con 64 suscriptores CON filtro ≤ 0.05 ms (misma
  forma del contrato previo de test_gevent.c, que ya exigía ≤ 0.05 ms
  con 32 suscriptores sin filtro; medido con GT_Budget).
- Búsqueda del slot de tráfico: O(16) por emisión, tabla fija.

## Oráculo (puerta 4)

`../../../test/gevent/test_gevent_f0.c` (gtest): filtro exacto (pasa/bloquea), mask
0 = todo, prioridad solo entre los que pasan, desconexión segura, tráfico por
evento (emitted/dispatched/skipped/drops, orden de primera aparición,
tabla llena), fuzz GT_Fuzz ≥ 10k iters con réplica del modelo
(dispatched esperado por filtro) y determinismo ×2, presupuesto
medido. Suite previa (75/75 + gestos + fuzz) intacta; ASan/UBSan.

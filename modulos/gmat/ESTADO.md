# ESTADO.md — gmat (módulo 24, P-03/B7, ALFA)

## Versión: v0.1.0 — contrato S1 implementado, oráculo y demo en verde

### Unidades cerradas

**U1 — docs (dos mundos).** `docs/MOTOR.md`: fusión documentada ANTES
de programar. Mecánica de bgfx (sort key 64, radix, cache por hash),
formato de DOOM-3 (clases de época + coverage + material por defecto),
inventario de Irrlicht (minimización de cambios de estado), interfaz
de Godot (defaults, coverage explícito). Convergencia S1 §3 aplicada
como reglas. Descartes: parsers de texto (host/gconf/gassets cargan),
next_pass (v0.2), interacciones luz-material (rlight/T5), hot-reload
(gevent).

**U2 — núcleo + oráculo en verde.** `src/gmat.h` + `src/gmat_core.c`.
- Registro en datos con nombre copiado, offset fino [-8,7] y defaults.
- Coverage derivado del estado (una fuente de verdad): blend →
  transparente por profundidad; alpha_ref → pase opaco por secuencia.
- Cola con sort key 64 (clase+offset | profundidad invertida | seq) y
  radix LSD estable de 4 pasadas sin alloc.
- Cache de estado por hash + Walk que cuenta transiciones reales.
- Oráculo: `tests/test_gmat.c` — 28 pass, 0 fail (ASan/UBSan verde).
- Verificación doble: golden re-leído contra el contrato (perforado en
  opaco, back-to-front, offsets que cruzan clases) antes de pushear.

**U3 — golden espejo.** `tests/golden/gmat_trace.golden`: orden de
dibujo + cambios de estado de 3 materiales + decal, congelados.

**U4 — demo 3 materiales.** `demo/demo_gmat.c`: pared/valla/cristal +
decal con offset cruzado; orden observado conforme al contrato S1.

### Fricción medida

- Unidad completa en ~38 min reales de contador (docs 6, código 14,
  oráculo+golden 10, demo 8).
- Dos fricciones de compilación: GMatSystem/GMatStats tenían que ser
  tipos públicos (el host posee storages, cero malloc) — restructurado
  el header; GMAT_MAX_NAME movido al header público.
- Decisión de diseño corregida en revisión: alpha_ref NO cambia la
  clase (queda en el pase opaco declarado), solo blend sube a ALPHA —
  primera versión del código los agrupaba mal; corregido antes del
  primer golden.

### Próximas unidades (propuestas al COORD, no asignadas)

- v0.2: next_pass encadenable (G2); hot-reload vía gevent (P-03).
- Puentes: rlight consume la cola; postfx (S2) engancha tras la última
  pasada de luz (coherente con T5/S2).
- Presupuesto de radix medido con cola grande (100k) cuando exista
  gjob (presupuesto por fase).

## Sonda R2 (ALFA, j4, M2-5/M3 BACKLOG): 3 materiales en 1 frame

`demo/r2_sonda.c` (make r2): criterio R2 del MANIFIESTO-PARIDAD headless
— opaco (CL_OPAQUE, no blend), alfa (CL_ALPHA, blend) y aditivo (CL_FX,
blend) sometidos DESORDENADOS en un frame; el sort key de 64 bits los
emite: opacos front-to-back (depth directa ascendente), luego clase
ALPHA back-to-front (depth INVERTIDA en la key, lejos primero), sin
ningún sorting manual del host. Semánticas verificadas en el camino: los
materiales con blend=true suben a clase ALPHA (class_of), y el empate de
keys se resuelve estable (mismo input en un segundo sistema → cola
idéntica índice a índice). Determinista ×2 (diff vacío), ASan+UBSan
limpio, oráculo 28/28 intacto.

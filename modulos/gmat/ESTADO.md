# ESTADO.md — gmat (módulo 24, P-03/B7, ALFA)

## Versión: v0.2.0 — next_pass encadenable (G2), oráculo 28/0 + 25 checks en verde

### Unidad v0.2 — next_pass (estilo Godot G2, leído como concepto; sin transcripción)

- `GMAT_SetNextPass(s, id, next_id)`: encadena un material tras otro. Valida:
  auto-ciclo (`GMAT_ERR_ARG`), id inexistente y cierre de ciclo existente
  (búsqueda O(prof) siguiendo la cadena). `-1` desencadena.
- `GMAT_Walk` dibuja base + cadena COMPLETA de cada submit: la cadena NO
  ocupa hueco de cola y HEREDA el sort key del eslabón base.
- Almacén `next` es del HOST (int* en GMAT_Init): cero malloc tras Init.
- Oráculo nuevo `../../test/gmat/test_gmat_nextpass.c`: 25 checks, 0 fallos
  (ASan/UBSan verde); v1 28/0 y demo intactos.

### Hallazgos medidos (v0.2)

- **La cadena es por MATERIAL, no por ítem**: al reencadenar un material,
  TODOS sus submits encadenan (el almacén vive en el registro, no en la
  cola). Medido: 4 ítems del mismo material → 12 draws, 14 chain_draws.
- **Stats acumulativas entre Walks**: `GMAT_Walk` re-recorre toda la cola
  cada llamada, así que chain_draws/changes son acumulados del sistema, no
  del último Walk. Documentado en el header; el oráculo lo fija.

### Fricción medida (v0.2)

- Unidad ~45 min de contador real: código 20, oráculo 18, Makefile/docs 7.
- Fricción principal: la expectativa inicial del oráculo (8 draws para 4
  ítems encadenados) era de ítem; la semántica medida es por material y el
  check se corrigió contra la medida (12), no al revés.
- GMAT_Init cambió de firma (next_storage): call sites de tests y demo
  actualizados mecánicamente; el oráculo v1 detecta cualquier regresión.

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
- Oráculo: `../../test/gmat/test_gmat.c` — 28 pass, 0 fail (ASan/UBSan verde).
- Verificación doble: golden re-leído contra el contrato (perforado en
  opaco, back-to-front, offsets que cruzan clases) antes de pushear.

**U3 — golden espejo.** `../../test/gmat/golden/gmat_trace.golden`: orden de
dibujo + cambios de estado de 3 materiales + decal, congelados.

**U4 — demo 3 materiales.** `../../examples/gmat/demo_gmat.c`: pared/valla/cristal +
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

`../../examples/gmat/r2_sonda.c` (make r2): criterio R2 del MANIFIESTO-PARIDAD headless
— opaco (CL_OPAQUE, no blend), alfa (CL_ALPHA, blend) y aditivo (CL_FX,
blend) sometidos DESORDENADOS en un frame; el sort key de 64 bits los
emite: opacos front-to-back (depth directa ascendente), luego clase
ALPHA back-to-front (depth INVERTIDA en la key, lejos primero), sin
ningún sorting manual del host. Semánticas verificadas en el camino: los
materiales con blend=true suben a clase ALPHA (class_of), y el empate de
keys se resuelve estable (mismo input en un segundo sistema → cola
idéntica índice a índice). Determinista ×2 (diff vacío), ASan+UBSan
limpio, oráculo 28/28 intacto.
### Unidad v0.2.1 — demo de aceptación R2 (jornada 4, ALFA)

- `../../examples/gmat/demo_gmat_r2.c`: criterio literal del MANIFIESTO (R2): 3 materiales
  (muro opaco / cristal alfa / fuego aditivo) en 1 frame SIN sorting manual:
  el host envía 6 ítems en orden revuelto y el radix los deja opacos
  cerca→lejos (SEQ) y transparentes lejos→cerca (DEPTH), con la pasada
  next_pass del cristal (brillo) dibujada INMEDIATAMENTE tras su base.
- Oráculo de la demo: 17/0 — orden por clase y profundidad, draws=8
  (6 ítems + 2 chain_draws), 0 ooms, frame ×2 idéntico byte a byte (memcmp
  de cola+stats) + FNV-1a del orden = 94243574.
- ASan/UBSan limpio (target `r2-asan` vía `asan`), 0 warnings; suite v1 28/0
  y nextpass 25/0 intactas.
- Base: gmat v0.2.0 de BRAVO (c59fe18, vibe/m2-5-a2-remap); rama de ALFA
  vibe/m3-2-gmat-r2-6cfb1a, mergeable por COORD.

## Demo visual autónoma + presupuesto (BRAVO, 2026-12-17)

Protocolo de madurez autónoma aplicado a gmat:

- `../../examples/gmat/demo_gmat_visual.c` + `make glshot`: la escena se pinta recorriendo
  la COLA ordenada (el orden de las llamadas de dibujo ES el orden que
  gmat emitió). La captura se verifica con `../../test/gmat/pixel_oracle.py`: 4/4 —
  (1) opacos front-to-back (muro d=0.1, caja d=0.5: la caja pinta encima),
  (2) translúcidos lejos→cerca con trampa anti-inverso (el centro de los
  tres solapados sale azul-encima; con el orden invertido saldría rojizo y
  el oráculo lo marca), (3) next_pass: el marco blanco se dibuja
  inmediatamente tras su base sin ocupar cola. El demo además afirma el
  orden emitido id a id y sale != 0 si el sort se rompe.
- Hallazgo del propio demo (doc corregida): los OPACOS salen
  front-to-back por PROFUNDIDAD (depth directa ascendente, seq como
  desempate), no por secuencia de envío — coherente con la sonda R2; el
  README no lo decía así.
- `make bench` (`../../test/gmat/bench_sort.c`): radix 4096 ítems ×200 → mediana
  ~115 µs, cero malloc (bajo ASan ~800 µs, sobrecoste esperado del
  sanitizador). Documentado en README.
- Suite intacta: 28/0 + 25/0 + r2 17/0, ASan/UBSan limpio.

Estado: CANDIDATO (a la espera del COORD) con demo autónoma verificable.


## 2026-12-18 — v0.3.0: F0 cerrado (ficha del catálogo §1.1)

**Alcance**: modelo de shading unificado (UNLIT/LAMBERT/PHONG como dato +
hash de pipeline), uniforms reflejo de la API (tabla canónica por modelo,
bloque float[16], defaults en Register, alpha_ref ESPEJA state.alpha_ref
— una sola fuente de verdad) e instancias de material (herencia bit a
bit, override por slot con mask observable, resolve O(16)).

**Decisiones de diseño**: `GMAT_Init` no cambia de firma (compatibilidad
28/0 + 25/0); el bloque vive dentro de `GMatDef` (cero storage extra del
host); `GMAT_StateHash` se conserva para compat y `GMAT_PipelineHash`
(state+shading) es la que usa `walk_one` — el cache de pipelines del
backend será por pipeline, no por raster-state. La cola sigue por
material base: las instancias son DATOS de uniforms (gbatch unifica en F1).

**Evidencia**: oráculo 87/0 con golden de traza byte a byte, suite v0.2
intacta (28+25+17), ASan/UBSan limpio, presupuesto con límite duro
(SetUniform 0.00001, InstResolve 0.00000, UniformDescs 0.000001),
glshot PIXEL_ORACLE_OK 8/8 (fila v0.3: el override de instancia SE VE
en pantalla) y 3 corridas byte a byte idénticas. Detalle en
docs/DISENO.md (§5 presupuestos, §6 oráculo) y ../../test/gmat/ultima_corrida.log.

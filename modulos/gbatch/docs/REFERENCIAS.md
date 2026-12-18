# gbatch — REFERENCIAS (puerta 1, ficha de creación del catálogo §6.10)

Qué se toma de cada ficha del cuartel
(`Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`) y qué se descarta.
Se adopta CONCEPTO, jamás código (GPL de id: lectura-concepto únicamente).

## bgfx — `alfa-B2-views-orden-frame.md` (BSD-2)

- **ADOPTA — SortKey plana de enteros + radix sort**: bgfx ordena el frame
  con una clave de 64 bits ordenada por radix sobre arrays planos (nunca
  comparadores con punteros). En gbatch la clave es de 48 bits:
  `material(16) | texture(16) | secuencia(16)`, con LSD radix de DOS
  pasadas de counting sort estable sobre la parte (material, textura):
  la secuencia —que ya es el orden de inserción— actúa de desempate, así
  el orden de salida es estable y determinista byte a byte.
- **ADOPTA — el orden como minimizador de cambios de estado**: agrupar
  por (material, textura) antes de dibujar es exactamente el modo
  SortProgram de bgfx (program/blend primero, depth después). gbatch no
  ordena por profundidad (eso es decisión del consumidor transparente);
  su contrato es el lote opaco.
- **DESCARTA** — encoders por hilo y doble búfer submit/render: ProtoLab
  es single-hilo (decisión de la casa); el presupuesto §5 se mide en un
  hilo.

## bgfx — `alfa-B1-arquitectura-abstraccion.md` (BSD-2)

- **ADOPTA — stats honestas del frame**: contadores visibles (added,
  visible, culled, batches, drawCalls) que el oráculo verifica con
  números exactos, como los stats de frame de bgfx.
- **ADOPTA — arrays planos e Init explícito sin globales ocultos**: todo
  el estado vive en un contexto estático de la casa con Init/Shutdown.
- **DESCARTA** — vtable de ~55 métodos y command buffer de recursos:
  gbatch NO toca la GPU; produce lotes de ids que un backend futuro
  (representa3d/gmesh) consume por punteros.

## id Tech 4 / Doom 3 — `alfa-T7-frame-memory.md` (GPL-2, concepto)

- **ADOPTA — presupuesto POR FRAME, no acumulado**: la memoria de frame
  de id Tech 4 se recicla de golpe en cada BeginFrame
  (R_ToggleSmpFrame, tr_local.h:1566). En gbatch toda la estadística y
  las colas se reinician en `GBA_BeginFrame`; nada se arrastra entre
  frames. (Lección de la jornada perdida de OMEGA: su gbatch cayó en
  presupuesto acumulado — contrato aquí desde el diseño.)
- **DESCARTA** — bump allocator propio: los buffers son estáticos con
  máximos fijos (estilo Quake, ficha T3), no hay asignación en frame.

## Quake — `alfa-T3-bsp-pvs.md` (GPL-2, concepto)

- **ADOPTA — buffers estáticos con máximos fijos**: MAX_MAP_* de Quake
  como estilo (GBA_MAX_DRAWABLES / GBA_MAX_BATCHES), cero malloc en
  caliente, coincidente con §4.2 de la casa.
- **DESCARTA** — PVS/BSP propio: el culling de gbatch es por frustum de
  cámara (planos de `camera::RLC_Frustum`), no por celdas precalculadas;
  un PVS por celdas es terreno de gstream (ya existe).

## Godot — `alfa-G1-render-pipeline.md` (MIT)

- **ADOPTA — dos políticas de orden documentadas**: Godot ordena opaco
  por material/geometría (SortKey de `GeometryInstanceSurfaceDataCache`)
  y transparente por profundidad. gbatch implementa la primera (lotes por
  material+textura con orden estable) y deja la segunda fuera de su
  contrato (el consumidor elige reordenar dentro del lote si es
  transparente).
- **DESCARTA** — forward+ clustered y timestamps de pase: GPU moderna,
  fuera del presupuesto del Celeron 847 / HD 2000 (FILTRO 1 de la casa).

## handmade-hero — `bravo-H2-replay-determinismo.md` (MIT, concepto)

- **ADOPTA — determinismo total del orden**: el orden de salida es
  función pura de la secuencia de `GBA_Add` + los planos: sin hashes de
  memoria, sin reloj, sin punteros en el estado observable. El oráculo
  exige gemelas byte a byte y golden.
- **ADOPTA — contadores acumulativos de depuración FUERA de la
  comparación byte a byte** (lección de los oráculos de la jornada
  perdida): las stats de depuración no entran en los goldens.

## Descartes transversales

Occlusion culling por HZB/queries (techo de la ficha): exige lectura de
profundidad GPU; queda como techo F1 posterior, NO en el mínimo. El techo
que SÍ entra en esta unidad es **instancing**: lote que comparte mesh se
marca instanciado (1 draw call conceptual con N instancias), verificado
con 10k objetos del mismo mesh en el oráculo.

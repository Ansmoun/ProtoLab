# gmat — ENGINE.md (fusión documentada antes de programar)

P-03/B7: implementación v1 del contrato S1 (síntesis de Godot G2, bgfx
B1/B2, Irrlicht I2 y DOOM-3 T2). Materiales declarativos en datos con
cola de render de sort key plana. C99 puro, sin raylib en núcleo/oráculo
(raylib entra en la demo 3D cuando exista el puente).

## Dos mundos, una decisión

**Moderno (S1 §2-§4).** El orden de dibujo es DATO del material: clases
de sort fijas + offset fino (DOOM-3 T2), coverage que decide la cola
(alpha-test al pase opaco, mezcla a la transparente por profundidad
— I2/T2/G2 convergen), estado de pasada explícito (blend/cull/depth)
con cache por hash (B1/B2), defaults y material por defecto ante fallo
(G2/T2), sort key de 64 bits con radix sort (B2) y presupuesto medible.

**Época (T2 DOOM-3, I2 Irrlicht).** Material como texto declarado fuera
del código; minimización de cambios de estado (OnSetMaterial solo al
cambiar); tabla de clases de época (SUBVIEW…POST_PROCESS).

**Fusión adoptada (v1).**
- Clases fijas en orden de época: BACKGROUND(0) → OPAQUE → DECAL →
  ALPHA → FX → POST_PROCESS (6; techo 8 para crecer).
- Coverage derivado del ESTADO (una sola fuente de verdad): alpha_ref>0
  ⇒ ALPHA_REF (va al pase opaco con test), blend ⇒ TRANSPARENT (cola
  por profundidad), resto ⇒ OPAQUE.
- Sort key 64: bits [63:56] clase+offset fino firmado (offset ∈ [-8,7]
  sumado a la clase), bits [55:32] profundidad normalizada (24 bits,
  invertida para la cola transparente: lejos primero), bits [31:0]
  secuencia (estable, radix estable la respeta).
- Radix sort de 4 pasadas de 16 bits (LSD, estable, sin alloc: buffer
  de trabajo del host).
- Cache de "pipelines" por hash del estado de pasada: cambiar de
  material con el mismo estado NO cuenta como cambio de estado (B1/B2,
  I2).
- Material por defecto: id 0 reservado ("default"), se devuelve cuando
  Find no encuentra el nombre (T2/G2).
- Contadores para telemetry: submits, cambios de estado reales, OOMs.

**Descartes documentados.** Parsers de texto de materiales (el host o
gconf/gassets cargan los datos; v1 registra por API); next_pass
encadenable (v0.2, G2); interacciones luz-material (T5: viven en
rlight, no aquí); hot-reload (viene con gevent, el registro por API es
determinista y el golden lo exige).

## Golden espejo

`../../../test/gmat/golden/gmat_trace.golden` congela el orden de dibujo de un
script con 3 materiales (opaco, perforado, translúcido) + decal +
fuera de rango: mismo orden observable, mismos cambios de estado.

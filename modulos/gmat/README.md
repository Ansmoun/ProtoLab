# gmat — P-03/B7: materiales declarativos (módulo 24)

Implementación v1 del contrato S1 (síntesis de Godot G2 + bgfx B1/B2 +
Irrlicht I2 + DOOM-3 T2, ficha alfa-S1 en Central). El orden de dibujo
es DATO del material.

## Contrato (src/gmat.h)

- REGISTRO: `GMAT_Register` con (nombre, clase de sort, offset fino
  [-8,7], estado de pasada, shader). Duplicado = `GMAT_ERR_DUP`. El id
  0 es el material por defecto; `GMAT_Find` fallido → el host usa el
  default (T2/G2).
- COVERAGE derivado del estado (una fuente de verdad): `blend` ⇒ cola
  transparente (clase ALPHA, orden por profundidad, lejos primero);
  `alpha_ref > 0` ⇒ perforado que queda en el PASE OPAQUE ordenado por
  secuencia (minimiza cambios de estado); resto ⇒ su clase declarada.
- SORT KEY de 64 bits: clase+offset [63:56] | profundidad normalizada
  invertida para translúcidos [55:32] | secuencia [31:0]. Radix LSD
  estable de 4 pasadas de 16 bits, sin alloc (buffer del host).
- CACHE DE ESTADO: `GMAT_StateHash` (FNV-1a del estado de pasada);
  `GMAT_Walk` simula el dibujo y cuenta transiciones reales — dos
  materiales con igual estado no pagan cambio (B1/B2, I2).
- OBSERVABLES: submits/sorted/state_changes/ooms para telemetry (12).

## Demo (3 materiales + decal)

`make demo` — pared (opaca), valla (perforada), cristal (translúcida),
decal con offset +2 que CRUZA clases (semántica de escala de DOOM-3).
Orden observado: opacos por secuencia → translúcidos back-to-front.

## Estado

- Oráculo 28/0 en verde (también bajo ASan/UBSan) + golden espejo del
  orden de dibujo (`tests/golden/gmat_trace.golden`).
- Pendiente v0.2: next_pass encadenable (G2), hot-reload vía gevent
  (P-03), tabla de pares (entidad,luz) de T5 en rlight.

## Next pass (v0.2, Godot G2 como concepto)

`GMAT_SetNextPass(s, id, next_id)` encadena un material tras otro (decal →
lit → composite, G2). La cadena NO ocupa hueco de cola y hereda el sort del
eslabón base; es por MATERIAL (todos los submits de un material encadenan).
Almacén `next` del host: cero malloc tras Init. Oráculo:
`tests/test_gmat_nextpass.c` (25 checks, `make test` lo corre; `make asan`
lo corre con ASan/UBSan).

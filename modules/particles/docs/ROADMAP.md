# ROADMAP — Particulas (modulo 1)

## Fase 1 — Nucleo de decision (CERRADA, UNIDAD 1)
- [x] `rlpt.h` API publica: emisores-como-dato (cono, area, rate+burst,
      curvas de tamano/color, gravedad+friccion, presupuesto propio),
      pool estatico de 1024, calidad 0-3, semilla inyectable.
- [x] `rlpt_core.c`: spawn por acumulador a paso fijo (1/120 s), cono con
      distribucion uniforme en el disco, swap-remove sin malloc, determinismo
      xorshift32. docs/ENGINE.md (dos mundos) ANTES de programar.
- [x] Oraculo: `../../../test/particles/test_core.c` **92/92 checks** con numeros exactos
      (spawn/posicion exactos, muerte al paso 12, gravedad semi-implicita,
      friccion exponencial, curvas lerp en t=0.5, presupuesto global y por
      emisor con descartes, caja de emision, determinismo misma semilla /
      distinto mundo con otra, limites).
- [x] **Coste medido: 0.0017 ms/Tick con 240 vivas y 4 emisores** (contrato
      ≤ 0.05 ms; ~30x de margen). Cero malloc.
- [x] Compile-out `-DRLPT_DISABLED` probado (`make ghost`).

## Fase 2 — Capa raylib + demo (CERRADA, UNIDAD 2)
- [x] `rlpt_raylib.h`: `RLPT_Draw2D(additive)` (circulos con curva de
      tamano/color; blending aditivo para chispas) + `RLPT_Pos3` para
      billboards 3D del consumidor.
- [x] `../../../examples/particles/demo.c` "la forja": smoke (alpha), chispas de martillazo
      (aditivas + gravedad + friccion + trauma a Camara (3) por API) y
      lluvia de la nave (caja de emision de medio ancho). Medida con
      Telemetria (14) por su API publica (scope `particles_tick`).
- [x] **Segunda pasada con raylib 6 REAL (RLSW software, Xvfb)**: compila
      sin warnings, corre, captura verificada por analisis de pixeles
      (smoke ~3.6k px, lluvia presente a lo ancho, yunque y textos) con
      `--shot` a 300 frames. Nota de entorno: la captura de rlsw sale con
      canales BGR y volteada verticalmente (peculiaridad de la captura del
      renderer software, no del modulo; en GPU real no aplica).

## Fase 3 — Verificacion visual fina (laboratorio con GPU, NO bloqueante)
- [ ] Revisar en movimiento: cono de chispas al SPACE, trauma de camara
      acoplado, escalones de calidad F2/F3/F4 con conteo de vivas visible.

## Fase 4 — Extensiones (propuestas, NO empiezan sin orden)
- Subemisores (smoke que pare chispas) con presupuesto heredado.
- Colision con mundo via Fisicas (8) por API cuando exista (hook ya anotado).
- Billboard 3D con textura de la epoca (sprite de 8 frames) en la capa raylib.
- Emisores con forma circular/esferica ademas de caja.

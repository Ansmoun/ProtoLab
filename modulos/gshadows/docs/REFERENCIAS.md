# gshadows — REFERENCIAS (puertas 1-2, unidad F3 #11 del catálogo §6.10)

Unidad: **1 mapa direccional 1024² con cascada simple (2 niveles), bias
estable sin acne**; techo del catálogo: 2-3 cascadas. Referencias del
catálogo: Doom 3 (concepto stencil) — ficha id Tech 4 T6; Filament (CSM) —
**SIN ficha cuartel de sombras** (Filament tiene alfa-F1 materiales y
alfa-F2 luz física; ninguna cita shadow maps — anotado honestamente,
precedente Godot debug shapes en gdraw e Irrlicht en gmesh).

## Qué adoptamos (fichas cuartel, con citas)

**id Tech 4 T6 `alfa-T6-sombras-stencil.md` — el MODELADO de sombras, no
la técnica.** La ficha es explícita: "para un renderer moderno (C99/raylib)
probablemente convenga shadow-map en vez de stencil-volumes; esta ficha
documenta el MODELADO (quién proyecta, cuándo, con qué presupuesto), no la
técnica". ADOTAMOS tres piezas de modelado: (a) "los triángulos se RECORTAN
al frustum de la luz ANTES de proyectar" (tr_stencilshadow.cpp:1217) → el
frustum de la luz se ajusta AL CONTENIDO (fit al slice de la cámara), nunca
al mundo entero: el mapa 1024² se gasta en lo que se ve; (b) "expansión
acotada documentada... el caso peor se presupuesta" → todo techo de
gshadows se declara y se audita (cascadas, texel snap, bias); (c) "solo
generan sombra las superficies con coverage OPACO" y la supresión por IDs
(Interaction.cpp:916) → el backface/alpha del occlusor es decisión del
backend; gshadows solo consume profundidad. NO copiamos: stencil volumes,
z-fail, passes de culling front/back (técnica y riesgo legal histórico que
la propia ficha marca NO replicar).

**handmade hero H2 `bravo-H2-replay-determinismo.md` — determinismo como
contrato de la casa.** "Estado inicial + input = sesión completa" y la
reproducción bit-exacto. ADOTAMOS: los splits de cascada y las matrices de
luz son FUNCIÓN PURA de (near, far, dirección, parámetros) — la misma
entrada produce las mismas matrices bit a bit (verificado con golden sin
timings); sin estado oculto entre frames.

**camera F0 (módulo de la casa, cerrado) — frustum y proyección como
dato.** El frustum de cámara (RLC_Frustum, 6 planos) y los parámetros
near/far/fov existen; gshadows los CONSUME como dato (gdivide el slice por
los splits; nunca recalcula la proyección de la cámara). Precedente
gbatch/gdraw: consumidor de frustum, no productor.

**Contratos de la casa (gbatch/gdraw/gconsole/gdemo).** Pools fijos, cero
malloc, sin reloj ni azar, techos honestos con error contable, golden SIN
timings, fuzz 20k con modelo espejo, presupuestos GT_Budget con holgura
ASan ×10.

## Qué descartamos y por qué

- **Stencil volumes / z-fail (T6)**: la ficha lo marca NO replicar; el
  catálogo pide shadow-map.
- **CSM con N cascadas > 3**: techo del catálogo; 2 niveles son el mínimo
  pedido y la API acepta hasta 3 (GSH_MAX_CASCADAS = 3, LLENO honesto).
- **PCF / suavizado de bordes**: decisión del backend al muestrear;
  gshadows da el test binario con bias y el valor de profundidad para
  que el backend filtre.
- **Sombras puntuales (point/spot) y mapas por luz múltiples**: 1 mapa
  DIRECCIONAL es el alcance; las otras luces son de glight (BETA, otra IA).
- **Fit con estabilización por movimiento de cámara (anti-shimmer por
  última posición)**: el texel snap determinista sobre la dirección de
  luz fija cubre el "bias estable" pedido; el snapping dependiente de
  cámara por frame se nota para después (rendimiento, no corrección).

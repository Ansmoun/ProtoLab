# DEBUGDRAW — contrato P-08 de la extensión de telemetry (rld)

Documento de contrato de la unidad v0.4.0 (P-08, MODULOS-PENDIENTES:
"Debug draw — candidato a extensión de telemetry, su territorio natural").
Lee `src/rld.h` (API). La capa raylib (dibujar las primitivas) llega después.

## 1. Qué decide este núcleo

La lista de primitivas de depuración del frame: QUÉ existe, en qué ORDEN,
con qué color y CUÁNTO dura. La capa gráfica solo dibuja lo que
`RLD_Get` devuelve. C99 puro, cero malloc, cero relojes: la vida es un
contador de frames y el alpha es Q8 entero. Determinista byte a byte.

## 2. Primitivas de época barata

LINE2 · CIRCLE2 (centro+radio; la poligonización es de la capa) ·
BOX2 (wire AABB) · LINE3 · BOX3 (wire AABB 3D; las 12 aristas las genera
la capa). Texto y gizmos con rotación: fuera de v0.4.0 (el texto exige
fuente; anotado, sin implementar).

## 3. Paleta de época

16 colores fijos por ÍNDICE (la primitiva no guarda RGB); `RLD_ColorRGB`
expone la tabla 0xRRGGBB. Índice inválido → primitiva rechazada.

## 4. Persistencia por frames con alpha Q8

`persist` = frames de vida declarados (0 = solo el frame de emisión).
`RLD_BeginFrame` decae `life--`, purga las caducadas PRESERVANDO el orden
de emisión (sin swaps) y recalcula `alpha_q8 = life*255/total` (piso
entero, determinista: persist 3 → 255, 170, 85). Una efímera vive
exactamente su frame; una de persist 1 no llega al segundo BeginFrame.

## 5. Presupuesto fijo con eviction contable

RLD_MAX_PRIMS (1024). Si se llena, la primitiva NUEVA se descarta con
`RLD_Dropped++` — la lista viva NUNCA se reordena (el backend puede
cachear índices). `RLD_Added`/`RLD_Dropped`/`RLD_ByType` son los
observables para telemetry (este mismo módulo: `RLT_Count`).

## 6. Verificación

- Oráculo `../../../test/telemetry/test_rld.c` (**1065 checks**, incluye el barrido del
  presupuesto): paleta, rechazos defensivos (color/persist/radio/nulos),
  orden de emisión estable, campos exactos, purga de efímeras, alpha Q8
  con números exactos (3→255/170/85), eviction contable sin reordenar,
  y ESPEJO GOLDEN de 5 frames (`../../../test/telemetry/golden/telemetry_debugdraw_trace.golden`,
  verificado a mano; regenerar con `-DRLD_GEN_GOLDEN` solo ante cambio
  de contrato).
- Fantasma `../../../test/telemetry/ghost_rld.c` con `-DRLD_DISABLED`. `make test` ejecuta
  los suites previos del módulo + los dos nuevos.
- ASan limpio.

## 7. Capa fina de dibujo (rld_raylib.h)

Header-only, mismo patrón que ginput_raylib.h: incluye "raylib.h" ANTES
(real o stub). NO decide nada: recorre las primitivas vivas en orden de
emisión y las traduce — `RLD_Draw2D` (LINE2→DrawLineEx, CIRCLE2→
DrawCircleLines, BOX2→4 aristas) y `RLD_Draw3D` (LINE3→DrawLine3D,
BOX3→12 aristas exactas del AABB). Color = paleta por índice + alpha_q8
del frame. Validación: `../../../test/telemetry/test_rld_layer.c` contra stub grabador
(23 checks: número de llamadas, coords y colores exactos, alpha aplicado,
2D/3D se ignoran mutuamente). La corrida con raylib REAL (rlcheck, como
ginput) queda para el setup del cuartel.

## Demo headless (sin raylib)

`make demo-rld` (o el binario `build/demo_rld`) recorre un frame de caza
de bugs en 4 fases deterministas: escena (grid, waypoint, selección,
raycast + línea temporizada persist 3), persistencia (purga de efímeras,
decaimiento 255 → 170 → 85, re-emisión por frame), presupuesto (llenado
de 1024 con 16 desbordes contables y orden de emisión estable) y resumen
(paleta 16 colores + checksum). La salida se archiva como captura dorada
`../../../test/telemetry/golden/rld_demo_v1.txt` y debe reproducirse byte a byte
(`make golden-rld` la regenera solo ante cambio de contrato).

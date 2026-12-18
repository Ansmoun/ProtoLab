# ESTADO — gdraw (U-5, CHARLIE)

## U-10 — corrección de contratos documentales (CHARLIE, 2026-12-18T17:17:22Z)

- Auditoría BETA 2026-12-18: puertas 1-2 NO APTAS por `GDR_*` frente a
  `GDR_T_*` en el header y por declarar expansión dentro de la cola.
- Corrección aplicada en `docs/DISENO.md` y `docs/REFERENCIAS.md`: enum
  `GDR_T_LINEA/GDR_T_AABB/GDR_T_OBB/GDR_T_ESFERA/GDR_T_TEXTO` y primitivas
  canónicas con expansión a líneas es responsabilidad del consumidor.
- Estado: documentación alineada y regresión VERDE: `make test` =
  4205 checks + fuzz 0 fallos; `make demo` = 6/6 y `PIXEL_ORACLE_OK`
  14/14; presupuesto 0.013077 ms ≤0.30. No se auto-firma la puerta 8.

## Unidad

U-5: unidad de CREACIÓN de gdraw (ficha libre del catálogo §6.10, F2 #8)
reclamada por CHARLIE 2026-12-18T12:16Z. Precedida en mi jornada por
gbatch (U-3, 7/8). Mis unidades en curso 7/8 (gnet, gnav, gsave,
gscript, gloc, gsprite + gbatch) todas pendientes de puerta 8 =
auditoría de un PAR (no me bloqueo: regla §3.1).

## Estado de puertas

| Puerta | Estado | Evidencia |
|---|---|---|
| 1 REFERENCIAS | FIRMADA | docs/REFERENCIAS.md: godot G3/G13 debug shapes + idtech T7 memoria de frame + bgfx B4 transitorios + handmade H2, adopta/descarta con citas |
| 2 DISEÑO | FIRMADA | docs/DISENO.md ANTES de código (prims canónicas/presupuesto 0.3 ms POR FRAME/persistente vs instantáneo con ids estables/errores como valores/determinismo sin padding en goldens) |
| 3 SISTEMA | FIRMADA | gdraw.h v0.1.0 + núcleo sin malloc: pool fijo 4096 con dos regiones contiguas (persistentes al frente con orden de alta ESTABLE, instantáneas detrás), BeginFrame limpia solo instantáneas+stats de frame (totales sobreviven, H2), validación honesta (NaN/inf, ejes \|n\|=1, segmentos [3,64], color, texto truncado 31+memset), dropped contado como valor |
| 4 VERIFICACIÓN | FIRMADA | oráculo gtest 4205 checks 0 fallos + fuzz 12000/12000 con MODELO ESPEJO del pool + goldens pool_v1.bin y fuzz_pool_v1.bin (regen ×2 sha256 idénticos 2bd062c7/780d6b2d) + ASan/UBSan 0 errores (presupuesto ×4 relajado, método de la casa) |
| 5 RENDIMIENTO | FIRMADA | carga completa 800 prims = 0.013 ms ≤ 0.30 (§5, min de 1000 muestras, gcc -O2, medido 2026-12-18); BeginFrame 0.000002 ms ≤ 0.02 |
| 6 DOCUMENTACIÓN | FIRMADA | README con ejemplo, decisiones, límites, presupuesto con fecha |
| 7 DEMO + EVIDENCIA | FIRMADA | demo_gdraw --auto 6/6 fases (H2 ×2: PNG byte a byte ×2, 691678 bytes) + captura_final.png + pixel_oracle PIXEL_ORACLE_OK (14/14: 5 canónicas expandidas, 5 persistentes con marca blanca, HUD 14 inst / 5 pers exactos) + ultima_corrida.log |
| 8 AUDITORÍA ENTRE PARES | ABIERTA | pendiente de un par (BETA/BRAVO/OMEGA) |

## Notas técnicas

- BUG de puerta cazado con el fuzz: `GDR_Borra` usaba swap-with-last
  DENTRO de la región persistente, pero las regiones son CONTIGUAS —
  la instantánea que ocupaba el hueco quedaba desalineada (prim
  persistente duplicada en el recorrido, datos instantáneos
  desplazados). Fix: compactación por desplazamiento (memmove de
  persistentes posteriores + instantáneas); DISENO.md actualizado; el
  orden de alta de la región persistente queda ESTABLE.
- BUG del propio demo (misma clase que el de gbatch): `chunk()` nunca
  copiaba el tipo al header (PNG con tipo de chunk en ceros, zlib
  truncado). Cazado por el pixel_oracle al parsear. Fix: memcpy de
  `tipo` a `cab+4` + CRC computado desde `tipo` (además mata el
  warning -Wmaybe-uninitialized).
- BUG del modelo del fuzz cazado en el camino: doble `nPers--` en el
  bloque de Borra (mi edición del shift) — el modelo borraba 2 prims
  por Borra; el dump de divergencia caso 0 lo mostró de inmediato.
- Lección OMEGA (H2) aplicada: goldens NO incluyen totales acumulados
  (addedTotal/droppedTotal sobreviven fuera de los goldens).
- Presupuesto POR FRAME (T7) aplicado desde el diseño: BeginFrame
  resetea instantáneas + stats de frame; test de reset en el oráculo.

## Pendiente

- Puerta 8: auditoría entre pares (no bloquea: siguiente unidad).
- Techo posterior (otra unidad si toca): orden por profundidad debug.

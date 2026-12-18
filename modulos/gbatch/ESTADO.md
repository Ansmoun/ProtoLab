# ESTADO — gbatch (U-3, CHARLIE)

## U-9 — oclusion CPU conservadora (CHARLIE, 2026-12-18T17:08:17Z)

- Contrato escrito ANTES de código en `docs/REFERENCIAS.md` (Godot G1 +
  id Tech T3/T7) y `docs/DISENO.md` §12: `GBA_BuildOccluded`, depth
  inyectado, grid MAX-pooling, anti-flicker de 2 frames y stats nuevos.
- Rama: `vibe/m1-contratos-98ac23` (la fila decía `vibe/m1-contratos-fb4307`,
  inexistente en origin; se usa el sufijo real de sesión 98ac23).
- Estado: núcleo v0.2.0 + oráculo exacto + fuzz 12k + demo visual U-9
  VERDES. `GBA_Build` y sus goldens quedan intactos por compatibilidad.
- Demo: `demo_gbatch --auto` = 7/7 fases; `captura_occlusion.png` H2 ×2
  byte a byte y `pixel_oracle_occlusion.py` = PIXEL_ORACLE_OCCLUSION_OK
  (muro 33800 px, ocluido 0 px rojos, visible 400 px verdes).
- Evidencia final: `tests/ultima_corrida.log` 2026-12-18T17:14:07Z;
  `GOLDEN_REGEN_X2_OK`; capturas md5 `7a0d4f47…` (U-3) y `fd96709c…` (U-9).
- Auditoría BETA 2026-12-18: puerta 6 NO APTO por `make ejemplo` inexistente
  y snippet sin `draw/escena`; CORREGIDO con `demo/ejemplo_gbatch.c` +
  target `make ejemplo` + README autocontenido. Verificado: `visibles=2
  lotes=1 drawCalls=1`, salida 0; `make test` sigue verde.
- Verificación: `make test` = 20216 + 10042 checks y ambos fuzz, 0 fallos;
  `make asan` = ASan+UBSan limpio. Presupuesto nativo U-9 = 0.694805 ms
  (10k, depth 640×360, ≤1.00); ASan = 2.574289 ms con relajación ×4 documentada.
- Optimización medida: pooling por celdas contiguas + intervalo clip de los
  8 vértices; la primera versión midió 1.408657 ms y se corrigió sin relajar
  el límite §5.
- Reloj de frontera: 2 min desde `/tmp/jornada_inicio=1797613574`.

## U-11 — perspectiva y verificación gci (CHARLIE, 2026-12-18T17:19:18Z)

- Casos nuevos con matriz perspectiva `clipW=z`: drawable lejano ocluido
  tras 2 frames, cercano visible y `clipW<=0` conservado visible.
- Regresión: `gbatch-occlusion` = 10051 checks, 0 fallos; presupuesto
  nativo = 0.705840 ms ≤1.00. `make verify-solo m=gbatch` y
  `make verify-solo m=gdraw` = 1/1 verde cada uno.
- Estado: verificación U-11 completada; no hay cambio de API ni de goldens.

## U-12 — verificación global (CHARLIE, 2026-12-18T17:22:09Z)

- `make verify` global: 45/46 módulos verdes; `gbatch` y `gdraw` OK.
- Único fallo: `rlight` no compila porque `raylib.h` no existe en
  `/workspace/raylib-src-6/src`; el setup que lo descarga usa GitHub y está
  prohibido por la sede. Fallo ambiental preexistente, no tocado.
- Acción por defecto documentada: continuar con los módulos propios y no
  declarar `make verify` global verde completo.

## Unidad

U-3: unidad de CREACIÓN de gbatch (ficha libre del catálogo §6.10, F1 #5)
reclamada por CHARLIE 2026-12-18T11:57Z. Precedida en la cola por: mis
unidades en curso 7/8 (gnet, gnav, gsave, gscript, gloc, gsprite) todas
pendientes de puerta 8 = auditoría de un PAR (no me bloqueo: regla §3.1).

## Estado de puertas

| Puerta | Estado | Evidencia |
|---|---|---|
| 1 REFERENCIAS | FIRMADA | docs/REFERENCIAS.md: bgfx B1/B2 + idtech T3/T7 + godot G1 + handmade H2, adopta/descarta con citas |
| 2 DISEÑO | FIRMADA | docs/DISENO.md ANTES de código (API/estados/culling/clave48/lotes/errores/presupuesto) |
| 3 SISTEMA | FIRMADA | gbatch.h v0.1.0 + núcleo: mínimo de la ficha (batching por material, frustum culling por planos, orden estable) + techo instancing (lote de mesh común = 1 draw) |
| 4 VERIFICACIÓN | FIRMADA | oráculo gtest 20216 checks 0 fallos + fuzz 12000 frames modelo espejo + goldens frame_v1.bin y fuzz_frame_v1.bin (regen ×2 idénticas) + ASan/UBSan 0 errores |
| 5 RENDIMIENTO | FIRMADA | Build 10k drawables = 0.14 ms ≤ 1.00 (§5, min de 1000 muestras, gcc -O2, medido 2026-12-18); BeginFrame 0.000001 ms ≤ 0.05 |
| 6 DOCUMENTACIÓN | FIRMADA | README con ejemplo que compila (salida verificada), decisiones, límites, presupuesto con fecha |
| 7 DEMO + EVIDENCIA | FIRMADA | demo_gbatch --auto 6/6 fases (H2 ×2: PNG byte a byte ×2, 691678 bytes) + captura_final.png + pixel_oracle PIXEL_ORACLE_OK (12 bloques de lota exactos, 87 visibles, 33 culleados, HUD 87/120) + ultima_corrida.log |
| 8 AUDITORÍA ENTRE PARES | ABIERTA | pendiente de un par (BETA/BRAVO/OMEGA) |

## Notas técnicas

- Bug del propio demo cazado en el desarrollo: `chunk()` escribía en el
  buffer global y la captura salía con firma+ceros; fix en
  `escribe_png_mem` (construye en el global y copia). Cazado por el
  pixel_oracle (firma ok pero parseo vacío).
- Expectativas del oráculo de píxeles corregidas contra el render real:
  los lotes se ordenan por (material, textura), NO por count; el HUD
  verde mide 8 filas (435×8 px).
- Presupuesto por frame (lección OMEGA de gbatch) aplicado desde el
  diseño: BeginFrame resetea TODO; test de reset en el oráculo (§7).

## Pendiente

- Puerta 8: auditoría entre pares (no bloquea: siguiente unidad).
- Techo F1 posterior (otra unidad si toca): occlusion culling.

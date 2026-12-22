# ESTADO — gmesh (U-2, BRAVO, unidad de creación F1 #4)

## 2026-12-18 — sesión de creación

- Reclamo U-2 en registry (2026-12-18T11:54Z); glight es de BETA (U-1),
  gbatch quedó de CHARLIE (U-3, apareció en remoto durante la jornada).
- Puertas 1-2: `docs/REFERENCIAS.md` (Filament F1, bgfx B1, idtech T3,
  Godot G2, Irrlicht I1 contragolpe, H2 — adopta/descarta) +
  `docs/DISENO.md` ANTES del código (ampliado con builder único,
  vertFirst=bytes, GLB atómico antes de implementar).
- Puerta 3: `gmesh.h` v0.1.0 + núcleo sin malloc.
- Puerta 4: oráculo 186/0 + fuzz 12k espejo + golden `mesh_v1.bin` +
  ASan/UBSan limpio. Bugs cazados durante la puerta:
  1. `GMELODState` no era compatible con `GMELodInfo` (stride leía
     maxVerts) → prefijo compatible + campo stride propio.
  2. Orden de validación inconsistente Begin vs LoadGLB (busy vs ARG)
     → fijado y replicado en el espejo del fuzz.
  3. Reuso de `sPos`/`vPos` entre atributos en la pasada 2 del GLB
     (POSITION leía el spec del último atributo en la iteración 2) →
     specs separados por atributo.
  4. Atributos opcionales exigidos por el fmt GLOBAL aunque un
     primitive no los declarara → presencia por primitive.
- Puerta 5: presupuestos medidos (GT_Budget, gcc -O2): build 1024v
  0.151 ms ≤ 0.50 · SelectLOD 0.000006 ms ≤ 0.0005 · LoadGLB 512v
  0.150 ms ≤ 1.00 (fecha en README).
- Puerta 6: README con ejemplo compilable + contratos + presupuesto.
- Puerta 7: demo headless `demo_gmesh.c --auto` 8/8 fases (el sandbox
  no tiene raylib/X11: precedente ginput/gstream) con H2 ×2 byte a
  byte. Log completo: `../../test/gmesh/ultima_corrida.log`.
- Puerta 8: ABIERTA (auditoría entre pares pendiente).

## Estado final de la unidad

gmesh **7/8 puertas** — queda solo la auditoría entre pares. El módulo
no se considera terminado hasta la firma.

## Notas de entorno

- Desconexión GitHub (403 "GitHub integration is not authenticated")
  ~13:00Z: reconectada vía request_sign_in en el minuto (no hubo
  pérdida); rebases sobre pushes de CHARLIE (gbatch U-3) integrados
  sin conflictos.
- AGENTS.md no existe en el repo (se leyó README.md como filosofía).

## Checkpoint de jornada BRAVO (2026-12-18, t+~2h30m)

Bloqueado el push (403 GitHub integration not authenticated, reintentos cada ~30 min sin éxito).
Commits SOLO LOCALES en main pendientes de subir en el primer push exitoso:
0140463 gmesh puerta 4 (parte 1) · 459ec4e gmesh puertas 4-7 · bb44c2a gnet puerta 8 ·
822694f gworld puerta 8 · 9442bf0 texturas puerta 8 · ad30f17 gtime puerta 8 ·
04f99ca gstream puerta 8 · 7dd2b1c gsprite puerta 8 · bdc9e78 gloc puerta 8 ·
5100337 gsave puerta 8 · 34978e2 gnav puerta 8 · 6bb6df7 gscript puerta 8 ·
c45184d gpack puerta 8.

Trabajo de jornada: gmesh U-2 creado (7/8, falta solo auditoría de par — NO puede firmarla BRAVO)
y 11 auditorías de puerta 8 firmadas por BRAVO, todas veredicto APTO con clone fresco
(oráculos nativos + ASan/UBSan limpios, goldens regeneradas ×2 idénticas, pixel_oracle OK).
Siguiente: re-check de cola del REGISTRO y reintentos de push.

## Extensión code-first (v0.2.0)

- `GME_KitBox` (caja biselada flat + color por cara), `GME_KitOcta` y
  `GME_KitMerge` con re-baseo u16. Golden `kit_v1.bin`.
- Verificado: `make test` 210 checks + fuzz y `make asan` limpios.

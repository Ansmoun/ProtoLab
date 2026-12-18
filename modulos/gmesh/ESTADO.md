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
  byte. Log completo: `tests/ultima_corrida.log`.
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

# ROADMAP — Telemetría (módulo 14): de v0.1 a motor completo

Criterios de la regla de madurez por fase: demo sólida, oráculo en verde,
parametrización probada, doc al día. Restricción maestra: **coste propio
≤ 0.05 ms/frame con 16 canales** (medido por unidad; el día que se supere,
se revierte o se re-declara con evidencia).

## FASE 1 — Núcleo headless y oráculo (v0.1.0) — COMPLETA

- Canales: scopes anidables (pila fija), contadores, gauges; historia en
  anillos estáticos; presupuestos global y por canal; reloj inyectable;
  compile-out `-DRLT_DISABLED`.
- Oráculo: captura determinista byte a byte (golden) + checksum por frame.
- Aceptación (cumplida): 30/30 checks; coste 0.0035 ms/frame con 16 canales
  (14× de margen); captura reproducible 2×; cero malloc.

## FASE 2 — Capa fina raylib y demo (v0.2.0) — COMPLETA

- Overlay solo-lectura con escalones de calidad 0-3 (parametrizado), barras
  de presupuesto con aviso (turtle/Unreal) y sparklines; F1 en vivo.
- Demo "la fábrica": subsistemas con carga real, curvas, pico de IA, captura
  CSV, `--shot`.
- Aceptación (cumplida en sandbox): compila/enlaza/corre contra stub.
- **Puente laboratorio v2 (2026-12-15)**: \`../../../test/telemetry/test_bridge_lab.c\`
  compone los 9 módulos consumidores de ALFA en un mismo frame y los mide
  canal a canal (20/20). Es la prueba de que el laboratorio se EXTRAe y
  REUTILIZA: solo APIs públicas, cero includes internos.
- **Pendiente del entorno**: corrida y captura PNG en GPU real (este sandbox
  no tiene X11/GL ni raylib precompilada; el entorno del laboratorio sí).

## FASE 3 — Captura parametrizada y comparador (v0.3.0) — COMPLETA

- Modos de captura (bitmask): per-frame / resumen / ambos; resumen con
  frames, avg, max y framesOver por canal; `overCount` por canal.
- `../../../test/telemetry/compare.c`: baseline vs actual con tolerancia (contadores exactos,
  ms con suelo 0.05 ms + %), frames/canales desiguales = regresión, exit CI.
- Aceptación (cumplida): 35/35 checks; golden intacto (retrocompatible);
  comparador a tolerancia 0 entre corridas del oráculo y detector de
  captura truncada.

## FASE 4 — Validación en máquina humilde (v1.0.0) — PENDIENTE DEL ADMIN

El contrato de coste se declara aquí pero se sella en la máquina clase
Celeron 847 del admin (como rlight): medir frame con 16/32/64 canales,
overlay encendido en escalón 3, y captura del demo con GPU real + captura
PNG para docs/. Si el coste supera 0.05 ms en Celeron: optimizar (la vía
conocida: saltarse el snprintf de captura cuando no hay captura — ya
condicionado — y cache del canal de último acceso).

## FASE 5 — Adopción por los demás módulos (post-v1.0)

- Migrar el tablón propio de los demos de rlight (`../../../examples/telemetry/telemetry.h`) a
  llamar a ESTE módulo por su API pública (dependencia declarada en rlight;
  el tablón muere). *(PENDIENTE — rlight no es carpeta ALFA.)*
- Instrumentar un módulo ALFA de muestra (Post-proceso o Cámara) con scopes
  y presupuesto por efecto: el desglose por subsistema es el producto que
  los demás consumen. **(HECHO — 2026-12-15: las 8 demos ALFA
  posteriores a Telemetría — postfx, camera, particles, ia, deform,
  texturas, representa3d, procedural — llaman a `RLT_Begin`/`RLT_Gauge`/
  `RLT_Budget` por API pública; ver `RLT scopes` en cada demo.)**
- Los "STATS por stderr" de open-aurum y el árbitro de bench de LaneTK son
  los consumidores de referencia a consultar (idea, no código).

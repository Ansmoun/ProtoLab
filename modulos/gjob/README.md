# gjob — base ADOPTADA: enkiTS (P-05)

Regla de adopción del admin (2026-12-15): base open-source madura + capa fina
amigable propia. Base adoptada: **enkiTS** (zlib, vendored en
`vendor/enkits/`, API C nativa; core C++14 — se compila con g++, la API
consumida por el motor es C).

## Demo validada (`make run`, headless) — 5/5 PASS

| # | Característica | Oráculo |
|---|----------------|---------|
| 1 | Scheduler con >= 2 task-threads | 4 task-threads |
| 2 | Paralelismo real | >= 2 hilos ejecutaron tareas |
| 3 | **Reducción determinista** | suma idéntica en 3 corridas |
| 4 | Desglose fijo | 4096 resultados exactos por fórmula, sin carreras |
| 5 | Presupuesto | 3x4096 tareas en 0.0002 s |

## Cómo cuadra con la filosofía retro/determinista

enkiTS reparte rangos sin orden garantizado ENTRE hilos — pero gjob
garantiza el determinismo por contrato:
- **Desglose fijo**: `enkiAddTaskSetMinRange` con split constante; cada
  índice calcula SIEMPRE lo mismo sin importar el hilo (verificado en demo).
- **Reducción secuencial en orden fijo**: los resultados se acumulan por
  índice en un pase determinista (sin atomics flotantes).
- Así hay multihilo real SIN romper el mismo-binario-mismo-resultado.

## Plan de integración (unidad de P-05)

1. Capa fina `gj_*`: presupuesto por frame (max µs), cola por sistema con
   prioridades, prohibido malloc dentro de tareas (arena de frame de gmem).
2. Regla: los sistemas declaran si son paralelizables; el tick del gworld
   orquesta (flecs multithreading opcional en sistemas marcados).

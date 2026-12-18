# glight — ProtoLab F1 #6: forward 8 luces (U-1, BETA 2026-12-19)

Módulo NUEVO creado por BETA desde el catálogo §6.10 del testamento
v1.1 (mínimo: forward 8 luces dir/point/spot con atenuación física;
techo: clustered forward, probes).

## Estructura

```
glight/
  Makefile            test | fuzz | asan | clean
  src/glight.h        API pública (compile-out planeado para el puente)
  src/glight_core.c   núcleo: almacén estático de 8 luces + Eval puro
  tests/test_glight.c oráculo gtest (62 checks con números)
  tests/fuzz_glight.c fuzz 12k ops con modelo de estado + goldens
  docs/REFERENCIAS.md puerta 1 (filament F2 + doom3 D1 + bgfx B3/B2 + idtech T2)
  docs/DISENO.md      puerta 2 (ficha de creación §6.10 completa)
  ESTADO.md           unidades cerradas con evidencia
```

## Verificación

- `make test` — oráculo 62/62 + fuzz 12k 3/3 (modelo de estado espejo
  con reasignación swap-with-last, Eval puro ×2, fórmula del contrato
  reescrita independiente, ventanado exacto).
- `make asan` — 0 errores.
- Presupuesto: EvalAll 8 luces = 0.000019 ms nativo ≤ 0.005
  (GT_Budget límite duro; ×56 de margen incluso bajo ASan).
- BUG de puerta 4: GLT_Add(NULL)/GLT_Set(NULL) desreferenciaban antes
  de validar (SEGV bajo ASan) — fijado con null-check previo.

## Presupuesto

| Operación | Medido (nativo) | Límite duro |
|---|---|---|
| GLT_EvalAll 8 luces | 0.000019-0.000022 ms | 0.005 ms |

Miles de vértices por frame caben de sobra en la franja de render del
testamento §5; el consumidor (rl3d) decide por vértice o por píxel.

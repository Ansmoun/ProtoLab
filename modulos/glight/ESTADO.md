# ESTADO — glight (F1 #6, U-1)

## Unidades cerradas

### U-1 — Creación del módulo: puertas 1-2 + núcleo + oráculo/fuzz (BETA 2026-12-19)

- Reclamo en el REGISTRO (primera unidad numerada del testamento v1.1).
- Puerta 1: docs/REFERENCIAS.md — fichas filament F2 (unidades
  fotométricas: lux/candelas, epsilon de distancia, ventanado),
  doom3 D1 (luces como datos del mundo; descartado el pipeline de
  interacciones), bgfx B3/B2 (array fijo de 8 como uniform array;
  orden determinista), idtech T2 (dominio: glight no posee materiales).
- Puerta 2: docs/DISENO.md — ficha de creación completa ANTES del
  código: 3 clases de luz, contrato de ids-índice swap-with-last,
  validación honesta, determinismo (solo +,*,/; sin trascendentes salvo
  la normalización y la distancia, ambas sqrtf IEEE), presupuesto y
  verificación. Corrección de contrato durante la unidad: Eval devuelve
  IRRADIANCIA (puede superar la intensidad a d<1 — física, no bug).
- Puerta 3: src/glight.h (API) + src/glight_core.c (núcleo sin malloc,
  cero GPU, errores como valores).
- Puerta 4: oráculo gtest 62/62 (atenuación calibrada, ventanado
  exacto, cono con falloff y escalón, validación sin corromper,
  swap-with-last, EvalAll con cap, golden de escena) + fuzz 12k con
  modelo de estado espejo (normalización bit a bit, fórmula del
  contrato reescrita independiente, pureza ×2, invariantes de stats)
  + goldens estables (3 corridas byte a byte) + GT_Budget.
- **BUG cazado**: GLT_Add(NULL)/GLT_Set(NULL) desreferenciaban antes
  de validar → SEGV (ASan lo señaló al primer intento del oráculo).
  Fix: null-check antes de copiar. Cubierto por checks de regresión.
- ASan+UBSan: 0 errores. Presupuesto: EvalAll 8 luces 0.000019 ms
  nativo ≤ 0.005 (×56 de margen bajo ASan).

Pendiente para las siguientes unidades de glight: puerta 5-7 (capa
fina rl3d + demo visual con luces visibles y evidencia), puerta 8
(auditoría entre pares).

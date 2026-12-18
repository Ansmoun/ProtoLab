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

### U-1 (cont.) — puertas 5-7 cerradas (BETA 2026-12-19)

- **Puerta 5 (rendimiento)**: presupuesto medido con fecha en README —
  EvalAll 8 luces = 0.000019-0.000022 ms (gcc -O2, método de la casa,
  10 000 pasos GT_Budget) ≤ 0.005 límite duro en el oráculo; bajo ASan
  0.000076 ms (×56 de margen, patrón texturas/gworld). Fecha 2026-12-19.
- **Puerta 6 (documentación)**: README reescrito con ejemplo que compila
  (compilado y corrido por BETA: salida 3.0000 / 27.5534 lux exactas),
  decisiones de diseño, límites, presupuesto medido y créditos.
- **Puerta 7 (demo + evidencia)**: demo visual AUTÓNOMA nueva
  (demo/demo_glight_visual.c): rasterizador software propio en C99 puro
  (sin raylib/X11/zlib: PNG con deflate stored, CRC32/adler32 propios)
  que pinta las contribuciones REALES de GLT_EvalAll: 3 paneles (point
  con caída inversa-cuadrado + círculo de ventanado, spot con bordes de
  cono 20°/45°, direccional constante) + HUD con 3 barras de
  contribución en el punto sonda vía EvalAll (dir 28 > spot 19 >
  point 11 px). H2 ×2: dos rasterizados byte a byte. Evidencia
  commiteada y reproducible EN ESTE sandbox: `make shot` =
  demo/captura_final.png (480x360) + tests/pixel_oracle.py (14 checks
  PIXEL_ORACLE_OK: perfil monótono, corte exacto en r, cono visible,
  plano constante, barras ordenadas) + tests/ultima_corrida.log.
- Demo headless ampliada a 9 fases (H2 determinismo incluido);
  make asan cubre oráculo + fuzz + AMBAS demos: 0 errores.
- **HALLAZGO de la demo (fix propio, no del núcleo)**: la rejilla usaba
  `(int)` (trunca hacia 0) en vez de floorf → líneas falsas de rejilla
  en coordenadas negativas; lo cazó el oráculo de píxeles en P3.
- Faltante: puerta 8 (auditoría entre pares).

### Corrección de contrato — BETA 2026-12-18

- `docs/DISENO.md` corregido contra `src/glight.h`, `src/glight_core.c`,
  README y oráculo: el cono rechaza `cosOuter > cosInner`; `GLT_EvalAll`
  escribe `min(count, cap)` y devuelve 0 con `out=NULL` o `cap<=0`;
  el límite duro es 0.005 ms; las contribuciones no son acotadas por la
  intensidad a d<1, sino no negativas e idénticas al modelo con
  ventanado exacto en r.
- No hay cambio de núcleo ni de oráculo: las cuatro frases contradictorias
  eran documentación. Verificación posterior: `make test`, `make demo`,
  `make shot` y `make asan` en la rama BETA.

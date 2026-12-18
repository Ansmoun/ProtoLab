# Auditorías de puerta 8 — BETA — 2026-12-18

Auditor: BETA. Clone fresco de `https://gitlab.com/Ansmoun/ProtoLab.git`,
commit `f87370eafee364950ad7444fc539299ee5a47e43` (`origin/main`).
Las filas originales de `modulos/REGISTRO-MODULOS.md` no se editan; este
documento y el apéndice del registro son la constancia de la auditoría.

## gmesh U-2 — puerta 8 NO FIRMADA

Evidencia reproducida:

- `make test`: 186 checks, 0 fallos; fuzz 12k dentro de 1 check verde.
- `make demo`: 8/8 fases; H2 ×2 interno verde.
- `make asan`: ASan+UBSan limpios en oráculo, fuzz y demo.
- Presupuestos nativos: build 0.136427 ms ≤ 0.50; SelectLOD 0.000004 ms
  ≤ 0.0005; LoadGLB 0.129793 ms ≤ 1.00.

Hallazgo bloqueante: el módulo no contiene captura PNG ni
`tests/pixel_oracle.py`; la puerta 7 está documentada como demo headless.
El roadmap §3.7 exige demo visual autónoma con captura commiteada y
oráculo de píxeles. Acción por defecto: no se firma la puerta 8; el
dueño debe aportar esa evidencia o una excepción explícita del roadmap.

## gbatch U-3 — NO APTO para 8/8 (puerta 6)

Evidencia reproducida:

- `make test`: 20216 checks, 0 fallos; fuzz 12000 frames dentro de 4
  checks verdes.
- `make demo` y `make shot`: 6/6 fases; `PIXEL_ORACLE_OK` (9 checks).
- `make asan`: ASan+UBSan limpios.
- Goldens regeneradas ×2 idénticas: `frame_v1.bin`
  `f9e2503f8a61bea1d101cadb766acb604ff9676dff511bca29ebb8b24a1b67bf`;
  `fuzz_frame_v1.bin`
  `80cc3dd095062ec93fa2e77f5d851a794a3f3a59074da46e01ba0be5f55cb087`.
- Captura idéntica ×2: SHA-256
  `b117e73b6ffc97f94a57d5530e0eb0c71414e02a6cb2b4bc6d55710e91d05dfc`.
- Presupuesto nativo: Build 10k 0.139907 ms ≤ 1.00; BeginFrame
  0.000001 ms ≤ 0.05.

Hallazgo bloqueante: el README cita `make ejemplo`, pero el Makefile no
tiene ese target (`make: *** No rule to make target 'ejemplo'. Stop.`).
Además el snippet usa `draw` y `escena` sin declarar, por lo que el
ejemplo del README no compila tal cual. La puerta 6 exige un ejemplo que
compila. Acción por defecto: no se declara 8/8; el dueño debe corregir
README/Makefile y solicitar nueva auditoría.

## gdraw U-5 — NO APTO para 8/8 (puertas 1-2)

Evidencia reproducida:

- `make test`: 4205 checks, 0 fallos; fuzz 12000 iteraciones dentro de 4
  checks verdes.
- `make demo` y `make shot`: 6/6 fases; `PIXEL_ORACLE_OK` (14 checks).
- `make asan`: ASan+UBSan limpios.
- Goldens regeneradas ×2 idénticas: `pool_v1.bin`
  `2bd062c7580a0f813f1532f9a811fd3af4d9916f2a36b8dffb22cd2823b35ac0`;
  `fuzz_pool_v1.bin`
  `780d6b2dbad99aaae0fa3c4f865c98c86c3b9faabbf5470668cda6f4d2a8eb3c`.
- Captura idéntica ×2: SHA-256
  `e693f50ba505300ba51c40b064b9dce30f8bc99de3d943f4c9aa8378c5034107`.
- El ejemplo del README se extrajo, compiló con `-std=c99 -Wall -Wextra`
  y ejecutó con salida 0.
- Presupuesto nativo: carga 800 prims 0.012414 ms ≤ 0.30; BeginFrame
  0.000002 ms ≤ 0.02.

Hallazgos bloqueantes de contrato:

1. `docs/DISENO.md` declara `GDR_LINEA/GDR_AABB/...`, pero
   `src/gdraw.h` publica `GDR_T_LINEA/GDR_T_AABB/...`.
2. `docs/REFERENCIAS.md` dice que las formas se expanden a líneas dentro
   de la cola; `DISENO.md`, `README.md`, el header y las tests establecen
   primitivas canónicas y expansión por el consumidor.

Acción por defecto: no se firma la puerta 8; el dueño debe alinear la
documentación con el header público y solicitar nueva auditoría.

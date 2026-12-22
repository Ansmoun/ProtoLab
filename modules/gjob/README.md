# gjob — módulo 26: Paralelismo ligero con presupuesto (P-05)

Scheduler de trabajos por frame, DETERMINISTA por contrato: orden de
ejecución y de reducción FIJOS (el resultado es el mismo que en
single-hilo, que es la regla no negociable de la casa), presupuesto por
frame en unidades de coste declaradas por cada trabajo, trabajos
aplazados (no descartados) con contador de aplazamiento, y estadísticas
contables para telemetry. C99 puro, cero malloc tras `Init`, cero reloj
del sistema.

## Uso mínimo

```c
#include "gjob.h"

GJConfig cfg = { 0, 8 };            /* maxJobs (0=256), presupuesto 8/frame */
GJ_Init(&cfg);

GJ_Define(&(GJJob){ .name = "ia",   .work = mi_ia,   .cost = 3 });
GJ_Define(&(GJJob){ .name = "fis",  .work = mi_fis,  .cost = 4, .prereq = 1 });
                                     /* prereq = ID+1 (base 1; 0 = ninguno) */

GJ_FrameBegin();
GJ_RunAll(&ctx);                    /* orden fijo; los que no caben se aplazan */
GJ_Reduce(mi_reduce, &acumulador, &ctx);  /* en orden de declaración */
const GJStats *st = GJ_Stats();     /* ran/deferred/costUsed consultables */
```

## Contrato del motor

- **Orden de ejecución** = orden de declaración con dependencias
  padres-antes-que-hijos (un prereq no declarado antes es `GJ_ERR_ARG`):
  la declaración ES la pasada topológica, sin grafo ni búsqueda.
- **Presupuesto**: cada trabajo declara su coste en unidades enteras;
  el frame ejecuta en orden hasta agotar el presupuesto. El trabajo que
  no cabe queda PENDIENTE y su contador de aplazamientos sube —
  O(trabajos activos), nada se recorre para reaccionar.
- **Reducción** (`GJ_Reduce`): se llama en orden de declaración y solo
  con los trabajos EJECUTADOS — nunca en orden de terminación. Mismo
  resultado que single-hilo.
- **Salida de un trabajo**: `work` escribe su parcial en `*out`
  (NULL = sin parcial); `GJ_Output(id)` lo consulta O(1).

## Verificación

- Oráculo (F0): `make test` — oráculo + fuzz + golden + presupuesto en un
  comando, todo sobre gtest (framework de verificación de la casa).
  Oráculo: 37 checks del oráculo clásico migrados 1:1 (orden de
  ejecución, reduce en orden fijo, prereq base 1, presupuesto con aplazos
  contables, hijos de aplazados aplazados, mundos gemelos memcmp,
  FULL/ARG/not-found, defecto 256, nombres) + fuzz determinista de 20k
  operaciones LCG con modelo exacto del scheduler verificado por frame
  (stats, orden de ejecución = declaración, prereq satisfecho antes,
  reduce solo ejecutados en orden, deferredTotal delta exacto y GLOBAL =
  suma por-trabajo, define prohibido dentro del frame = ARG, re-Init sin
  estado rancio) + golden byte a byte del estado final
  (`../../test/gjob/golden/fuzz_estado_v1.bin`) + presupuesto con límite duro.
  ASAN+UBSAN limpio.
- Golden: `make golden` — la captura de la demo es byte a byte
  `../../test/gjob/golden/captura_v1.txt`.
- Demo: `make demo` — 4 fases headless (presupuesto que aplaza,
  presupuesto justo, prereq aplazado con el padre, mundos gemelos).
- Coste medido (2026-12-18, GT_Budget límite duro ≤ 0.05 ms): RunAll de
  256 trabajos = 0.0006 ms/frame (2000 frames; 0.0024 bajo ASan).

## BUG de la unidad F0 (con regresión en el fuzz)

`GJStats.deferredTotal` estaba documentado pero NUNCA se actualizaba
(campo muerto que telemetry consumiría) e `Init` no limpiaba `g_stats`
(estado rancio entre re-Init). Fix en `gjob_core.c`: el núcleo acumula
el aplazamiento global y `Init` parte de cero; invariantes 59/60 del
fuzz lo vigilan (global == suma por-trabajo; re-Init en 0).

## Dependencias

NINGUNA. Núcleo y oráculo C99 puro sin librerías. La capa de hilos
(futura) irá ENCIMA de este núcleo: el orden de observación ya está
fijado por el contrato, así que paralelizar la ejecución no cambia el
resultado visible.

## Documentación

- `docs/MOTOR.md` — dos mundos (fases de la era clásica × job systems
  modernos: Unity/Unreal/enkiTS), fusión, descartes y coste declarado.

## Base adoptada (U69, 2026-12-15)

Evaluación de adopción de **enkiTS** (zlib, `vendor/`) con demo de
aceptación (`make demo_enkits`, 5/5: 4 task-threads, reducción determinista
x3). La implementación propia de `src/` sigue siendo el módulo vivo;
`CREDITS.md` (raíz) indexa la atribución.

## Demo visual (madurez autónoma)

El scheduler REAL con 8 trabajos y presupuesto 8/frame: tabla en orden de
declaración (padres antes que hijos: "fisica" requiere "ia"), cada trabajo
con su coste y estado — verde EJECUTADO o amarillo APLAZADO con contador
acumulado (`GJ_DeferredCount`) —, barra de presupuesto gastado y banner de
orden fijo con la reducción en orden de declaración (mismo resultado que
single-hilo).

```sh
make glshot   # corre 240 frames, deja ../../examples/gjob/captura_final.png y pasa
              # ../../test/gjob/pixel_oracle.py (oráculo de píxeles, stdlib)
```

## Presupuesto de rendimiento

Cero malloc tras `Init`, cero reloj del sistema, reacción a aplazos en
O(trabajos activos). El oráculo y el golden son deterministas (la demo
headless compara mundos gemelos byte a byte). Bajo ASan/UBSan (-O1
instrumentado) los presupuestos se certifican a -O2 nativo (precedente
gconf/gphys).

## Madurez autónoma

Paquete de evidencia: `../../examples/gjob/captura_final.png` (corrida real raylib 6 con
`make glshot`), `../../test/gjob/pixel_oracle.py` (falla si pantalla negra o faltan
la tabla / estados EJECUTADO-APLAZADO / barra de presupuesto), 
`../../test/gjob/ultima_corrida.log` (oráculo gtest 298/298 = 37 clásicos 1:1 +
fuzz 20k + golden + presupuesto + banco, golden byte a byte + demo
gemelos IDÉNTICOS + ASan limpio, con fecha).

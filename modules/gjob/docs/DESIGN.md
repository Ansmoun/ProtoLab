# gjob — DISEÑO (puerta 2, testamento v1.0)

Contrato verificable del módulo. El PORQUÉ vive en `docs/MOTOR.md`; la
fuente de verdad de la API es `src/gjob.h`. Este documento se escribió
ANTES de la unidad de verificación F0 (migración del oráculo a gtest).

## API pública (headers finales — `src/gjob.h`, 20 símbolos)

- Vida: `GJ_Init(const GJConfig*) → int` (0 ok; -1 ya iniciado/cfg nula),
  `GJ_Shutdown()`.
- Definición (solo fase de setup, padres ANTES que hijos):
  `GJ_Define(const GJJob*) → id≥0 | GJ_ERR_*`, `GJ_Count()`,
  `GJ_Find(const char*) → id | -1`.
- Por frame: `GJ_FrameBegin()`, `GJ_RunAll(void* ctx) → 0 | GJ_ERR_ARG`
  (ctx NULL permitido si ningún trabajo lo usa),
  `GJ_Reduce(GJReduceFn, void* reduceUser, void* ctx) → 0 | GJ_ERR_ARG`,
  `GJ_Stats() → const GJStats*`.
- Consulta O(1): `GJ_Output(int id, void** out)`,
  `GJ_DeferredCount(int id) → uint64_t`, `GJ_GetError()`.
- Tipos: `GJConfig{maxJobs, frameBudget}` (0 = defecto 256 / ilimitado),
  `GJJob{name?, work, user, cost, prereq}` (prereq BASE 1: 0 = sin
  prereq), `GJStats{ran, deferred, costUsed, deferredTotal}`.

## Estructuras de datos

- Tabla fija de trabajos (arena estática del módulo, `maxJobs` del cfg):
  nombre copiado (diagnóstico), fn work, user, cost, prereq, contador de
  aplazamientos acumulado (uint64), salida parcial de la última frame.
- Estado por frame (en Init): presupuesto restante, flags ejecutado.
- CERO malloc tras Init; cero reloj del sistema; sin globales mutables
  fuera del contexto estático del módulo (única instancia, como ganchos).

## Máquina de estados del frame

1. `GJ_FrameBegin()`: resetea ran/deferred/costUsed y salidas; los
   acumuladores (`deferredTotal`) NUNCA se resetean por frame.
2. `GJ_RunAll(ctx)`: recorre los trabajos EN ORDEN DE DECLARACIÓN;
   - prereq no satisfecho (su trabajo no ejecutó esta frame) → aplazado
     (deferred++, deferredTotal++, sin ejecutar);
   - cost > presupuesto restante → aplazado ídem;
   - si no: ejecuta `work(user, ctx, &out)`, cost -= ...; rc < 0 del work
     = trabajo fallido (contabiliza como ejecutado, la salida queda
     intacta — decisión: el fallo del trabajo no aborta el frame).
3. `GJ_Reduce(fn, user, ctx)`: llama `fn(partial_i, user)` por cada
   trabajo EJECUTADO, EN ORDEN DE DECLARACIÓN (nunca de terminación).
4. `GJ_Shutdown()`: libera el estado; `GJ_Count() → -1` después.

## Códigos de error

`GJ_OK=0`, `GJ_ERR_ARG` (cfg/def nula, work nulo, prereq no declarado
antes, RunAll/Reduce fuera de frame con ctx no permitido),
`GJ_ERR_FULL` (maxJobs agotado), `GJ_ERR_NOT_FOUND` (id inexistente en
consultas). El último error se consulta con `GJ_GetError()`.

## Límites

- `maxJobs` defecto 256 (techo duro del cfg; ERROR_FULL al 257º).
- `frameBudget` defecto ilimitado; unidades de coste uint32 por frame.
- Un solo prereq por trabajo (grafo cadena/árbol, no DAG general: el
  prereq múltiple se compone con trabajos "y" intermedios — decisión v1
  documentada en MOTOR.md).
- Nombres: diagnóstico opcional (NULL permitido); `GJ_Find` O(n) solo en
  setup.

## Qué NO hace el módulo (fuera de alcance consciente)

- Sin hilos reales, sin work stealing, sin fibers, sin afinidad (capa
  futura ENCIMA; el núcleo fija el orden de observación).
- Sin presupuesto por tiempo de pared (prohibido: determinismo §4.2).
- Sin cancelación de trabajos en caliente (no hay handles vivos: el
  conjunto de trabajos se define en setup y no cambia por frame).
- Sin prioridades: el orden de declaración ES la prioridad.

## Determinismo (contrato §4.2 verificado)

- Misma definición + misma secuencia de FrameBegin/RunAll/Reduce → mismo
  log de ejecución, misma reducción y mismo estado final BIT A BIT
  (gemelos memcmp en el oráculo + golden byte a byte del fuzz).
- `deferredTotal` es uint64 acumulativo exacto: sin muestreo.

## Presupuesto (puerta 5, límite duro en el oráculo)

- RunAll de 256 trabajos con presupuesto activo ≤ 0.05 ms por frame
  (medición con GT_Budget sobre el oráculo; baseline previa: 0.0007 ms
  con 256 trabajos — margen ~70x). La medición se re-publica en README
  con fecha tras la unidad F0.

## Verificación (puerta 4 de esta unidad)

- Oráculo clásico (37 checks, 6 secciones) MIGRADO a gtest: mismos
  escenarios 1:1, fallos contabilizados (jamás exit() implícito).
- Fuzz gtest ≥ 10k iteraciones LCG: Define (cost/prereq binarios),
  FrameBegin/RunAll/Reduce,Shutdown+re-Init; invariantes por iteración:
  stats coherentes (ran+deferred == definidos sin prereq-pendiente),
  costUsed ≤ presupuesto, orden de ejecución = declaración respetando
  prereqs, reduce en orden de declaración con solo los ejecutados,
  deferredTotal monótono.
- Golden byte a byte NUEVA del estado final de una escena determinista
  (`../../../test/gjob/golden/fuzz_estado_v1.bin`, protocolo GT_UPDATE_GOLDEN=1).
- ASan+UBSan sobre oráculo y fuzz; `make test` = oráculo + fuzz en un
  comando.

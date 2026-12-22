# telemetry — DISEÑO (puerta 2, testamento v1.0)

Contrato verificable. El PORQUÉ vive en `docs/ENGINE.md`, el contrato
S4 auditado en `docs/API.md`. Fuentes de verdad de la API:
`src/rlt.h` (núcleo de telemetría) y `src/rld.h` (debug draw P-08).
Escrito ANTES de la unidad de verificación F0.

## rlt — telemetría por frame (`src/rlt.h`, 21 símbolos públicos)

- Ciclo: `RLT_Init(double frameBudgetMs)` (0 = sin presupuesto global),
  `RLT_Shutdown()`, `RLT_SetClock(RLT_ClockFn, void*)` (INYECTADO; defecto
  monotonic), `RLT_SetEnabled(int)` (soft-toggle runtime).
- Frame: `RLT_FrameBegin()` / `RLT_FrameEnd()` (cierra scopes colgados,
  agrega a historia, captura).
- Medición: `RLT_Begin(name) → id|-1` (creación perezosa), `RLT_End()`
  (cierra el scope más reciente), `RLT_Count(name, delta)`, 
  `RLT_Gauge(name, valor)` (último valor manda), `RLT_Budget(name, ms)`
  (presupuesto por canal). Macro `RLT_SCOPE/RLT_ENDZ` (Tracy).
- Lectura: `RLT_N`, `RLT_Get(index, RLT_Info*)`, `RLT_Find(name)`,
  `RLT_FrameMs()`, `RLT_FrameOverBudget()`.
- Captura determinista: `RLT_CaptureStart(FILE*, modo)` / `Stop()`,
  `RLT_FrameChecksum()` (FNV-1a de la fila del frame). Formato TEXTO
  estable: fila `f;<frame>;<frameMs>;<over>;name:ms/count;...` y resúmenes
  `s;name;t|g|c;...`.
- Límites: `RLT_MAX_CHANNELS 64`, `RLT_HISTORY 128` (anillo),
  `RLT_MAX_DEPTH 16`, nombre ≤ 31.
- Estados/errores: creación llena o apagado → id -1 (sin canales
  fantasma); over por canal (`info.over`) y global.

## rld — debug draw (`src/rld.h`, 12 símbolos públicos)

- Ciclo: `RLD_Init()`, `RLD_BeginFrame()` (decae persistencia, purga).
- Emisión: `RLD_Line2/Circle2/Box2/Line3/Box3(..., color, persist)`
  (persist 0 = solo este frame; n = n frames) → bool (false = rechazada:
  color/persist/parámetro inválido o presupuesto lleno).
- Lectura: `RLD_Count()`, `RLD_Get(i, RLD_Prim*)` (orden de emisión
  ESTABLE, la lista nunca se reordena), `RLD_Added()`, `RLD_Dropped()`,
  `RLD_ByType(type)`, `RLD_ColorRGB(i)` (paleta 16 fijos).
- Límites: `RLD_MAX_PRIMS 1024`; al llenarse la NUEVA se descarta con
  contador. Alpha Q8 decae linealmente con la vida (255·life/persist).
- Ghost: `-DRLD_DISABLED` compila-out total (firmas idénticas, coste 0).
- Capa raylib (`rld_raylib.h`): SOLO dibuja lo que `RLD_Get` devuelve
  (2D: box = 4 aristas; 3D: box = 12 aristas), verificada contra stub.

## Contrato S4 (puerta 3, verificado por B10)

1. Zonas nombradas por el propio código del pipeline; coste ~0 apagado.
2. Los números viven EN EL FRAME (historia por canal), no en muestreo.
3. Presupuesto por frame (global y por canal) con aviso `over`.
4. Captura determinista para oráculos (reloj inyectado + checksum).

## Determinismo (§4.2)

- Mismo guion (reloj falso + mismas llamadas) → misma captura BIT A BIT,
  mismos checksums FNV-1a por frame y mismos resúmenes. Cero reloj de
  pared en la lógica; cero malloc en el camino caliente; sin punteros en
  estados serializados (la captura es texto).

## Presupuestos (puerta 5, límite duro en el oráculo)

- rlt: frame completo con 16 canales begin/end ≤ 0.05 ms (GT_Budget;
  baseline 2026-12-17 ~0.001-0.002 ms). rld: emisión de 1024 primitivas
  + BeginFrame ≤ 0.10 ms por frame (límite duro nuevo de esta unidad;
  medición publicada con fecha).

## Verificación (puerta 4 de esta unidad)

- `test_core.c` (35 checks), `test_rld.c` (oráculo + golden espejo) y
  `test_rld_layer.c` (stub) MIGRADOS a gtest 1:1 (fallos contabilizados,
  jamás exit() implícito; el loop de presupuesto de rld mantiene su
  check por primitiva).
- Fuzz gtest 20k (reloj falso avanzado por LCG): Begin/End anidados,
  Count/Gauge/Budget, FrameBegin/End, SetEnabled, historial; invariantes
  por frame: FrameMs == delta del reloj falso, over coherente con
  presupuestos, canales ≤ 64, anillo ≤ 128, checksum determinista entre
  gemelas; + golden TEXTO de la captura completa
  (`../../../test/telemetry/golden/fuzz_capture_v1.txt`, GT_GoldenText).
- ASan+UBSan sobre oráculo y fuzz; `make test` integra todo.
- El puente de laboratorio (test_bridge_lab, 9 módulos consumidores) y el
  comparador de capturas siguen como evidencia de integración sin cambios.

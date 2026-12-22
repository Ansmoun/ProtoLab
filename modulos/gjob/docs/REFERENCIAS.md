# gjob — REFERENCIAS (puerta 1, testamento v1.0)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`) + código del repo. La base
documental original (dos mundos, fusión y descartes) vive en
`docs/MOTOR.md`; este archivo la pone en el formato de la puerta 1.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gjob |
|---|---|---|
| `defold/bravo-D36-jobsystem.md` (dmJobSystem: dependencias padre/hijo, callback en main, modo 0-hilos, time-limit por update) | si un job system pensado para el frame del juego justifica el presupuesto como dato | SÍ: el modo sin hilos con presupuesto ("JobSystemUpdate(context, time_limit)... el juego decide CUÁNTO trabajo gasta por frame", dmsdk jobsystem.h:104-109) es exactamente la decisión de gjob: presupuesto por frame, trabajos aplazados (no descartados). gjob lo hace DETERMINISTA: unidades de coste enteras declaradas por el trabajo en vez de tiempo de pared (prohibido en la lógica de la casa, roadmap §4.2). |
| `defold/bravo-D20-jobsystem.md` (handles con generación, jerarquía por enlaces, callbacks solo en el hilo dueño) | cómo se evita usar un job muerto | gjob usa ids de declaración estables (sin handles con generación porque NADA se libera en caliente: presupuestos fijos desde Init, como ganchos). La jerarquía se declara con prereq en base 1 ANTES de correr el frame — la clase entera de ciclos muere por construcción, como el padre-no-declarado de ganchos. |
| `godot/bravo-G39-workerthreadpool.md` + `godot/bravo-G14-worker-pool-resource-cache.md` (pool con 2 colas de prioridad, parallel-for con robo por contador, espera colaborativa) | qué da un pool genérico moderno | Se confirma el alcance v1: el pool con hilos y work-stealing NO entra (rompe el orden de observación y el determinismo de la casa). Lo que sí se toma: estadísticas contables O(1) de todo (ran/deferred/costUsed/deferredTotal) para que telemetry y la escalera de calidad reaccionen sin recorrer nada. La capa de hilos futura irá ENCIMA de este núcleo, que ya fija el orden de observación (contrato MOTOR.md §1). |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | La reducción se aplica en orden de DECLARACIÓN, jamás de terminación (Unity corregido): mismo input → mismo resultado bit a bit. El fuzz con gtest usa costes y prereqs binarios y golden byte a byte del estado final. Cero reloj del sistema en el scheduler. |
| `verificacion/*` (práctica de la casa) | verificación entre pares | Oráculo migrado a gtest (framework de la casa): checks contabilizados, goldens con regen explícita (`GT_UPDATE_GOLDEN=1`) + `cmp`, fuzz determinista por semilla, presupuesto con límite duro (`GT_Budget`). |

## Base vendored

- **enkiTS** (zlib, `vendor/enkits/`): base de referencia con demo C++
  (`../../../examples/gjob/demo_enkits.cpp`, oráculo enkiTS 5/5 en la evidencia previa).
  Se usa como CONTRASTE de comportamiento (task graph con dependencias),
  no como dependencia del núcleo: el núcleo gjob es C99 puro sin hilos.
  Atribución en CREDITS.md del repo y licencia zlib en `vendor/License.txt`.

## Práctica del repo que gjob ya sigue

- Cero malloc tras Init, presupuestos fijos, errores como valores
  (`GJ_ERR_*`), sin reloj del sistema — mismo contrato que ganchos/gmem.
- Golden de captura headless byte a byte (`../../../test/gjob/golden/captura_v1.txt`)
  y gemelos memcmp (dos mundos, misma secuencia = mismo log).
- Presupuesto medido: 0.0007 ms/frame con 256 trabajos (contrato ≤ 0.05).

## Qué se descarta y por qué

- **Hilos reales / work stealing / fibers** (Godot G39, enkiTS): el orden
  de terminación es libre y la reducción se rompe si se aplica en ese
  orden; la casa defiende el presupuesto con recorte contable, no con
  hilos. Capa futura encima, nunca dentro de este núcleo.
- **Presupuesto por TIEMPO de pared** (Defold time_limit): el reloj del
  sistema en la lógica viola el determinismo de la casa (roadmap §4.2);
  gjob usa unidades de coste declaradas por el propio trabajo.
- **Prioridades arbitrarias / afinidades** (Godot tiene solo 2 niveles y
  sin afinidades; enkiTS prioridades explícitas): el orden de declaración
  ES la prioridad — una sola política, verificable.
- **Cola FIFO ciego sin registro de aplazos** (Defold D36 "NO: FIFO
  ciego"): gjob registra cada aplazamiento por trabajo
  (`GJ_DeferredCount`) para que el juego reaccione.

## Licencias

Núcleo y oráculo: implementación propia C99. Fichas: lectura-concepto
(Defold License 1.0 SOLO concepto; Godot MIT concepto-con-cita de rutas).
enkiTS: zlib, vendored con su licencia, demo aparte del núcleo.

# API — Telemetría (módulo 14)

Referencia completa. El núcleo (`src/rlt.h` + `rlt_core.c`) no depende de
nada; el overlay (`src/rlt_raylib.h`) solo de raylib. Convención de coste:
todas las llamadas de medición son O(1) sin asignación; frame completo con
16 canales medido en **0.0035 ms** (restricción declarada: ≤ 0.05 ms).

## Núcleo

### Ciclo de vida
- `RLT_Init(double frameBudgetMs)` — reinicia todo el estado (arreglos
  estáticos, no hay malloc). `frameBudgetMs` = presupuesto global del frame
  (0 = sin presupuesto global).
- `RLT_Shutdown()` — cierra captura y limpia.
- `RLT_SetClock(RLT_ClockFn fn, void *user)` — **reloj inyectable**: la
  base del determinismo. Defecto: `clock_gettime(CLOCK_MONOTONIC)` (Windows:
  QPC). Para oráculos, un reloj manual que solo avanza cuando el guion lo
  dice. Llamar antes del primer frame.
- `RLT_SetEnabled(int on)` — soft-toggle de runtime (además del compile-out
  de build). Apagado: no crea canales, no mide, FrameBegin/End son nop.

### Por frame (la unidad: lección de Tracy `FrameMark` + el VBlank de época)
- `RLT_FrameBegin()` — limpia acumuladores del frame, arranca el reloj del
  frame, descarta scopes colgados de frames anteriores.
- `RLT_FrameEnd()` — cierra scopes colgados CON su tiempo (el frame manda),
  agrega cada canal (ms / contador / gauge), empuja historia al anillo,
  evalúa presupuestos (global y por canal), escribe la fila de captura y
  calcula su checksum.

### Medición
- `int RLT_Begin(const char *name)` / `void RLT_End()` — scope con nombre,
  anidable hasta `RLT_MAX_DEPTH` (16); el excedente se rechaza (-1) y End
  es seguro. El tiempo se acumula al canal (varios Begin del mismo nombre
  en un frame SUMAN, y el canal cuenta cuántas veces se llamó).
- `RLT_SCOPE(zvar, "nombre")` / `RLT_ENDZ(zvar)` — macro de zona a la Tracy.
- `int RLT_Count(const char *name, int delta)` — contador: acumula delta;
  el valor del frame es la suma; no guarda historia (los contadores no la
  necesitan: la tendencia vive en los scopes que los causan).
- `int RLT_Gauge(const char *name, double value)` — gauge: el último valor
  del frame manda; sí guarda historia.
- `void RLT_Budget(const char *name, double ms)` — presupuesto por canal
  (solo scopes). Al pasarse: `over` del canal y del frame.

### Lectura (O(1), sin copias de historia)
- `int RLT_N(void)`, `int RLT_Get(int index, RLT_Info *out)`,
  `int RLT_Find(const char *name)`.
- `RLT_Info`: `name, type (RLT_SCOPE_CH/COUNT_CH/GAUGE_CH), ms (último
  frame o valor del gauge), count, budgetMs, over, history, histLen,
  avgMs, maxMs, totalCount`. `history` apunta al anillo interno (128
  muestras): leerla es gratis, copiarla es cosa del consumidor.
- `double RLT_FrameMs(void)`, `int RLT_FrameOverBudget(void)` — el canal
  "frame" no gasta un canal: presupuesto y over son globales aparte.

### Captura determinista (el oráculo)
- `void RLT_CaptureStart(FILE *f, int mode)` / `RLT_CaptureStop()` — modo
  bitmask: `RLT_CAP_PER_FRAME` (1) fila por frame, `RLT_CAP_SUMMARY` (2)
  resumen al cerrar, `3` ambos.
- Fila por frame: `f;<frame>;<frameMs>;<over>;<name>:<payload>;...`
  payload = `<ms>` (scope), `c<count>` (contador), `g<valor>` (gauge).
- Resumen (una línea por canal al `CaptureStop`): scopes/gauges
  `s;<name>;t|g;<frames>;<avg>;<max>;<framesOver>;` y contadores
  `s;<name>;c;<total>;`.
- `unsigned long RLT_FrameChecksum(void)` — FNV-1a de la fila del último
  frame: comparar corridas sin archivos. Mismo guion → mismos checksums.
- Con reloj inyectado, la captura es byte a byte reproducible
  (`../../../test/telemetry/oracle.c` → `../../../test/telemetry/golden/captura_v1.txt`).
- `../../../test/telemetry/compare.c baseline actual [tol_pct]` — comparador de capturas para
  corridas de reloj REAL (demo F4): contadores exactos, ms con tolerancia
  relativa (defecto 5%) + suelo 0.05 ms; cuenta distinta de frames, canales
  ausentes o nuevos = regresión. Exit 1 si hay regresión (para CI).

## Overlay de raylib (`src/rlt_raylib.h`, solo lectura del núcleo)

- `RLTO_SetQuality(int 0..3)` — escalones: 0 apagado / 1 línea de frame /
  2 +canales con barras de presupuesto / 3 +sparklines de historia.
- `RLTO_SetPos(x, y)`, `RLTO_SetScale(pxPerMs)` — posición y escala de barras.
- `RLTO_Hotkeys()` — F1 cicla el escalon (llamarla es decisión del demo).
- `RLTO_Draw()` — una vez por frame dentro de `BeginDrawing()`; ordena los
  canales por coste descendente y pinta en rojo lo que pasa su presupuesto
  (el "turtle" de época: aviso barato, imposible ignorar).

## Errores comunes

- **"mis ms son 0"** — End sin Begin emparejado en el mismo frame, o el
  módulo está apagado (runtime o `-DRLT_DISABLED`).
- **"el over no se enciende"** — sin presupuesto declarado (`RLT_Init(0)` y
  sin `RLT_Budget`): 0 = sin presupuesto, nunca avisa.
- **"la historia se ve movida"** — el anillo es circular: leerla en orden de
  escritura usa el índice `(histHead - n + i) mod histLen`; el overlay ya lo
  hace (más vieja a la izquierda).
- **"compila en fantasma y no mide nada"** — así debe ser: revisa que no
  haya `-DRLT_DISABLED` en el build de producción.

## Decisiones de diseño (el porqué)

1. **Reloj inyectable, no envuelto**: sin él no hay oráculo objetivo; con él,
   la captura es determinista y el módulo sirve a CI sin GPU.
2. **Presupuesto como dato declarado, no convención** (Unreal/stat + turtle):
   el aviso over es computable, no subjetivo.
3. **Contadores sin historia** — la historia de un contador es ruido a 60 Hz;
   su tendencia se ve en el scope que lo causa.
4. **Anillos estáticos, no listas** — cero malloc en el camino caliente;
   memoria acotada de fábrica (64 canales × 128 × 4 B ≈ 32 KB).
5. **Compile-out a nivel de build** (Tracy): el costo de la instrumentación
   debe poder ser CERO en shipping, no "pequeño".
6. **El núcleo no sabe de raylib** — el módulo vive fuera del render
   (backlog: "agnóstico 2D/3D"); la capa fina es opt-in y sustituye al
   tablón propio de los demos de rlight cuando migren.

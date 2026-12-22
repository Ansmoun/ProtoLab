# gprofile — DISEÑO (puerta 2, ficha de creación catálogo §6.10 #7)

Contrato verificable ANTES del código. Todo lo de aquí se prueba con
números en la puerta 4 o se marca NO-objetivo.

## Modelo

- **Zonas nombradas con interning**: la primera llamada con un nombre
  lo registra en una tabla FIJA (64 zonas, cero malloc); el id es un
  índice estable para toda la sesión. Nombres > 31 chars se truncan
  (contrato documentado) — nunca desbordan.
- **Jerarquía por pila fija**: `GPR_ZoneBegin(id)` apila;
  `GPR_ZoneEnd()` desapila y acumula. Profundidad máxima 64 —
  `ZoneBegin` con la pila llena NO crashea: descarta con contador
  (`stats.discardedBegins`) y `ZoneEnd` emparejado se ignora (el
  emparejamiento se conserva exacto: por cada Begin descartado hay un
  End que se descarta).
- **Contabilidad por zona y por frame** (B1/B2):
  - `calls`: cuántas veces se abrió la zona este frame.
  - `totalNs`: coste TOTAL (con hijos) en nanosegundos Q32 (u64),
    medido con el reloj inyectado (delta entre Begin y End).
  - `selfNs`: total − suma de hijos directos (contabilidad EXACTA:
    self = total − Σ(hijos del mismo anidamiento), verificado con
    escenas de escenarios anidados con reloj falso).
  - `maxNs`: peor instancia del frame.
  - Totales de sesión (acumulativos): `totalCallsNs` etc. — fuera del
    golden byte a byte (lección OMEGA), verificados con checks.
- **Frame explícito**: `GPR_BeginFrame()` resetea las stats POR FRAME
  (no los totales) y valida que la pila quedó vacía (zona sin cerrar →
  se cierra automáticamente con el coste hasta el borde y se cuenta en
  `stats.unclosed`; los begins sin apilar pendientes de emparejar
  mueren con el frame). `GPR_EndFrame()` sella el frame: después de
  EndFrame, ZoneBegin abre el frame siguiente (idempotencia: doble
  EndFrame es no-op contado en `stats.badCalls`).
- **Top-N determinista**: `GPR_Top(out, n)` ordena por `selfNs` DESC,
  desempate por id ASC (orden estable, sin comparar punteros). Devuelve
  cuántas escribió (min(n, zonas con calls>0)).
- **Dump determinista**: `GPR_Dump(buf, cap)` escribe líneas
  `zona selfNs totalNs calls maxNs depth` ordenadas por id ASC —
  texto parseable (contrato telemetry), golden byte a byte con
  GT_GoldenText.
- **Reloj inyectado**: `GPR_SetClock(uint64_t (*fn)(void))` — unidad de
  NANOSEGUNDOS. Sin setear: el profiler usa un reloj nulo (todo delta
  0) y sigue siendo correcto (contabilidad exacta en ceros). Los tests
  inyectan reloj falso LCG; la demo inyecta el reloj real. PROHIBIDO
  llamar al reloj del muro dentro del núcleo.
- **Compile-out**: `-DGPR_DISABLED` (patrón rld de telemetry): los
  Begin/End se convierten en no-ops para instrumentar sin coste.

## API pública (contrato — src/gprofile.h)

```c
typedef struct GPRZoneStats {
    uint32_t calls;
    uint64_t totalNs;   /* con hijos */
    uint64_t selfNs;    /* total - hijos directos */
    uint64_t maxNs;     /* peor instancia del frame */
} GPRZoneStats;

int  GPR_Init(void);                    /* 0 ok; idempotente con Shutdown */
void GPR_Shutdown(void);
void GPR_SetClock(uint64_t (*fn)(void));/* nanosegundos; NULL = reloj nulo */

int  GPR_Zone(const char *name);        /* id estable; -1 tabla llena */
void GPR_ZoneBegin(int id);
void GPR_ZoneEnd(void);

void GPR_BeginFrame(void);
void GPR_EndFrame(void);

int  GPR_ZoneCount(void);
const GPRZoneStats *GPR_Stats(int id);  /* NULL si id malo */
int  GPR_Top(GPRZoneStats *out, int n); /* selfNs DESC, id ASC */
const char *GPR_ZoneName(int id);       /* NULL si id malo */

/* Totales de sesión (acumulativos): fuera del golden, verificados con
 * checks separados (lección OMEGA). 0 ok; -1 id malo. */
int  GPR_Session(int id, uint64_t *sumTotalNs, uint64_t *sumSelfNs,
                 uint32_t *sumCalls);

/* dump del frame: una línea por zona con calls>0, id ASC:
 * "nombre self total calls max\n" (nanosegundos). Devuelve chars. */
int  GPR_Dump(char *buf, int cap);

typedef struct GPRGlobalStats {
    uint64_t begins, ends, discardedBegins, unclosed, badCalls;
    uint32_t depthMax;
} GPRGlobalStats;
const GPRGlobalStats *GPR_Global(void);
```

| Operación | Éxito | Fracaso documentado |
|---|---|---|
| `GPR_Zone` | id 0..63 | -1 (64 zonas ocupadas; nombre nulo = -1) |
| `GPR_ZoneBegin` | apila | pila llena: descartado + contador |
| `GPR_ZoneEnd` | desapila y acumula | pila vacía: contado en badCalls |
| `GPR_Stats(id)` | stats del frame | NULL si id malo |
| `GPR_Top(out,n)` | cuántas escribió | n≤0 → 0 |
| `GPR_Dump` | chars escritos | truncado limpio (nunca desborda) |

## Estructuras y límites (cero malloc tras Init)

- 64 zonas × (nombre 32 + stats) — estático. Pila de 64 ids. Nada
  dinámico en ninguna ruta (ni Init: tabla estática).

## Determinismo (contrato de la casa)

- Mismo reloj inyectado + misma secuencia de llamadas → mismo dump
  byte a byte. Sin globales ocultas más allá del estado del módulo
  (contexto único, Init/Destroy explícitos). Sin tiempo de muro en la
  lógica (solo el reloj inyectado).

## Presupuesto (límite duro en el oráculo)

- Par `ZoneBegin+ZoneEnd` (zona hoja ya registrada) ≤ 0.0002 ms por
  par (medido, gcc -O2, método de la casa; holgura ASan documentada).
- `GPR_Top(10)` sobre 64 zonas ≤ 0.002 ms.
- Superarlo = bug de rendimiento con test de regresión.

## Verificación (puerta 4)

- Oráculo gtest: interning de nombres, jerarquía y self exactos con
  reloj falso (escenarios anidados con números exactos), emparejamiento
  Begin/End en todos los bordes (pila llena, End huérfano, zona sin
  cerrar al BeginFrame), Top-N orden y desempates, Dump golden,
  compile-out, presupuesto GT_Budget.
- Golden: `../../../test/gprofile/golden/profile_frame_v1.txt` (dump de la escena fija).
- Fuzz ≥ 20k ops con reloj falso LCG + modelo espejo (máquina de pila
  que replica contabilidad self/total) + invariantes por iteración.
- H2: la demo corre el escenario ×2 y compara el dump byte a byte;
  totales acumulativos verificados aparte (lección OMEGA).

## Benchmark de frames (extensión)

```c
#define GPR_MAX_FRAME_SAMPLES 1024
typedef struct GPRFrameStats {
    uint32_t count, dropped;
    uint64_t totalNs, avgNs, p99Ns, worstNs;
} GPRFrameStats;

void GPR_BenchmarkReset(void);
void GPR_BenchmarkSample(uint64_t frameNs);
const GPRFrameStats *GPR_BenchmarkStats(void);
```

- Muestras en array ordenado por inserción (sin malloc ni qsort).
  `count` = muestras almacenadas; al llegar a 1024, las siguientes se
  descartan y se cuenta en `dropped` (honesto, no sobrescribe).
- `avgNs = totalNs / count`; `p99Ns` = percentil nearest-rank sobre el
  array ordenado; `worstNs` = última. Con 0 muestras, todo 0.
- El caller inyecta `frameNs`; el núcleo no lee reloj. Útiles para la
  ruta fija de benchmark de fast-fps: avg/p99/worst + CPU/GPU por vista.

Verificación: muestras desordenadas 1..100 (avg 50, p99 99, worst 100),
capacidad/descards, reset, 0 muestras y ASan/UBSan.

## Qué NO hace gprofile

- No dibuja overlay (consumidor); no mide GPU; no muestrea; no
  persiste perfiles entre sesiones (export a telemetry: unidad futura).
- No registra más de 64 zonas ni más de 64 de profundidad (límites del
  contrato, contados honestamente al superarlos).

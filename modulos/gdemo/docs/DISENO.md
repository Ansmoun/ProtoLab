# gdemo — DISEÑO (puerta 2, ficha de creación catálogo §6.10 #10)

Contrato verificable ANTES del código. Todo lo de aquí se prueba con
números en la puerta 4 o se marca NO-objetivo.

## Modelo

- **Registro ordenado**: hasta 8 escenas, cada una con hasta 64 steps.
  `GDM_AddScene` copia el nombre truncado a 31 chars y rechaza duplicados
  por esa forma truncada. El orden de ejecución es el orden de registro.
- **Ciclo por escena**: callback `GDM_EVENT_INIT` (step=0), callbacks
  `GDM_EVENT_STEP` (step=0..steps-1) y callback `GDM_EVENT_SHUTDOWN`
  (step=steps). Un callback nulo es no-op explícito.
- **Errores como valores**: un callback que devuelve distinto de 0 detiene
  la run, cuenta `errors` y devuelve `GDM_ERR_CALLBACK`; no hay `exit()` ni
  asserts en release.
- **Parseo**: `argc/argv` sigue la convención C estándar e ignora `argv[0]`.
  Cada llamada puede cambiar de modo; sólo se rechazan modos contradictorios
  dentro de una misma llamada.
- **Modos de ejecución**: `--auto` ejecuta y deja la traza en memoria;
  `--list` sólo lista el registro; `--shot <path>` ejecuta y guarda el path
  para que la demo emita la captura. El núcleo no abre archivos ni ventanas.
- **Traza determinista**: líneas `scene=<name> event=init|step|shutdown`,
  `scene=<name> step=<n>` y `scene=<name> event=error phase=<fase> code=<n>`.
  La traza tiene capacidad fija y truncado limpio por línea completa;
  `logDropped` cuenta bytes/líneas no emitidos sin corromper el buffer.
- **Stats por run**: escenas registradas/ejecutadas, steps ejecutados,
  callbacks y errores. `GDM_Run` resetea stats de run y traza, pero conserva
  el registro; `GDM_Init` lo resetea todo.
- **Perfil headless (techo F2)**: `GDM_Profile` emite texto determinista con
  mode, registered/runScenes/runSteps/callbacks/errors/dropped y una línea por
  escena en id ASC. La demo `--auto` lo imprime después de la traza; no incluye
  acumulativos de sesión.

## API pública (contrato — src/gdemo.h)

```c
#define GDM_MAX_SCENES 8
#define GDM_MAX_STEPS 64
#define GDM_NAME_MAX 32
#define GDM_PATH_MAX 256
#define GDM_LOG_CAP 16384

typedef enum GDMMode {
    GDM_MODE_AUTO = 0,
    GDM_MODE_LIST = 1,
    GDM_MODE_SHOT = 2
} GDMMode;

typedef enum GDMEvent {
    GDM_EVENT_INIT = 0,
    GDM_EVENT_STEP = 1,
    GDM_EVENT_SHUTDOWN = 2
} GDMEvent;

typedef int (*GDMCallback)(GDMEvent event, uint32_t step, void *user);

typedef struct GDMSceneDef {
    const char *name;
    uint32_t steps;
    GDMCallback callback;
    void *user;
} GDMSceneDef;

typedef struct GDMStats {
    uint32_t scenesRegistered;
    uint32_t scenesRun;
    uint32_t stepsRun;
    uint32_t callbacks;
    uint32_t errors;
    uint32_t logDropped;
} GDMStats;

enum {
    GDM_OK = 0,
    GDM_ERR_INVALID = -1,
    GDM_ERR_FULL = -2,
    GDM_ERR_DUPLICATE = -3,
    GDM_ERR_NO_SCENES = -4,
    GDM_ERR_CALLBACK = -5,
    GDM_ERR_STATE = -6
};

int GDM_Init(void);
void GDM_Shutdown(void);
int GDM_AddScene(const GDMSceneDef *def);
int GDM_ParseArgs(int argc, char **argv);
GDMMode GDM_GetMode(void);
const char *GDM_GetShotPath(void);
int GDM_Run(void);
int GDM_List(char *buf, int cap);
int GDM_Log(char *buf, int cap);
int GDM_Profile(char *buf, int cap);
const GDMStats *GDM_GetStats(void);
```

| Operación | Éxito | Fracaso documentado |
|---|---|---|
| `GDM_AddScene` | 0 | NULL/name NULL/steps>64: `GDM_ERR_INVALID`; 8 escenas: `GDM_ERR_FULL`; nombre duplicado truncado: `GDM_ERR_DUPLICATE` |
| `GDM_ParseArgs` | 0 | opción desconocida, `--shot` sin path o modos contradictorios: `GDM_ERR_INVALID` |
| `GDM_Run` | 0 | sin_init/no escenas: `GDM_ERR_STATE`/`GDM_ERR_NO_SCENES`; callback falla: `GDM_ERR_CALLBACK` |
| `GDM_List`/`GDM_Log` | chars escritos | buffer NULL/cap≤0: 0; truncado limpio por línea completa |

## Estructuras y límites (cero malloc en execution)

- Registro estático de 8 escenas × (nombre 32 + def copia).
- Traza estática de 16 KiB; path estático de 256 bytes.
- Ninguna allocation dinámica en `AddScene`, `ParseArgs`, `Run`, `List` o
  `Log`; `Init`/`Shutdown` sólo reset de estado estático.

## Determinismo (contrato de la casa)

- Mismo registro + mismos callbacks + mismo user inicial → misma traza byte
  a byte. El núcleo no lee reloj, azar, variables de entorno ni punteros.
- Los callbacks reciben `(event, step, user)`; cualquier azar o dt debe ser
  inyectado por el consumer, nunca obtenido ocultamente.
- Dos runs consecutivas desde el mismo estado inicial producen el mismo
  hash de traza (H2 ×2).

## Presupuesto (límite duro en el oráculo)

- Run compuesta de 8 escenas × 64 steps con callback no-op ≤ 0.20 ms
  (gcc -O2, método de la casa; holgura ASan documentada).
- `GDM_List` de 8 escenas ≤ 0.02 ms.
- Superarlo = bug de rendimiento con test de regresión.

## Verificación (puerta 4)

- Oráculo gtest: registro, duplicados/truncado, límites, parseo de los 3
  modos, orden exacto de callbacks, error de callback, list/log golden,
  truncado de buffers y presupuestos GT_Budget.
- Golden: `tests/golden/traza_v1.txt` (run compuesta fija) y
  `tests/golden/perfil_v1.txt` (perfil headless).
- Fuzz ≥ 12k ops con modelo espejo del registro/runner + invariantes por
  iteración + H2 ×2 por caso.
- ASan+UBSan limpio; demo `--auto`/`--list`/`--shot` con evidencia.

## Qué NO hace gdemo

- No dibuja, no crea ventanas y no carga assets; la demo inyecta un canvas.
- No ejecuta scenes concurrentes ni reordered por prioridad.
- No persiste trazas ni perfiles entre sesiones; export a telemetry es una
  unidad posterior.
- No admite más de 8 escenas, 64 steps por escena ni paths >255 chars.
